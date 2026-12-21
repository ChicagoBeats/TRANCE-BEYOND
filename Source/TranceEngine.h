// Trance native synth engine - plain C++, no JUCE, no allocations in audio thread.
#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <memory>
#include <vector>

namespace tr
{
constexpr float kPi = 3.14159265358979f;
constexpr int kMaxVoices = 32;
constexpr int kMaxUnison = 8;

// Interface/engine quality. "Low" is deliberately gutted so it uses almost no CPU.
struct Quality
{
    int maxVoices, maxUnison, ctrlRate;
    bool reverb, drive;
    int uiFps;
};
inline Quality qualityFor (int idx)
{
    switch (idx)
    {
        case 0:  return { 4,  2, 64, false, false, 4  };   // Low
        case 1:  return { 8,  4, 32, true,  false, 12 };   // Medium
        case 2:  return { 16, 6, 16, true,  true,  24 };   // High
        default: return { 32, 8, 8,  true,  true,  30 };   // Ultra
    }
}

// One-shot sample (decoded by the plugin on the message thread, played by every voice, blendable with the synth).
struct Sample { std::vector<float> L, R; double sr = 44100.0; int root = 60; };

struct Params
{
    float vol = 0.7f;
    float atk = 0.01f, dec = 0.4f, sus = 0.7f, rel = 0.4f;
    float f1cut = 9000.f, f1res = 0.2f, f1drive = 0.f, f1env = 0.3f;
    float f2cut = 18000.f, f2res = 0.1f;
    float fine = 0.f, detune = 0.25f, spread = 0.5f;
    float lfoRate = 0.5f, lfoDepth = 0.f;
    int unison = 3, wave = 0, subOct = -1;
    int mono = 0, poly = kMaxVoices;            // mono: 0 poly, 1 mono, 2 legato
    float glide = 0.f;
    bool subOn = true, f1On = true, f2On = false;
    float sampleMix = 0.f, sampleTune = 0.f; bool sampleLoop = false;      // sampler blend
    float macCut = 1.f, macRes = 1.f, macDet = 1.f, macMotion = 0.f;       // set by the macro field (neutral = no change)
};

struct EnvCoef { float aInc, dCoef, rCoef, sus; };

struct Env
{
    enum { Idle, A, D, S, R } st = Idle;
    float v = 0.f;
    void gateOn()  { st = A; }
    void gateOff() { if (st != Idle) st = R; }
    inline float tick (const EnvCoef& c)
    {
        switch (st)
        {
            case A: v += c.aInc; if (v >= 1.f) { v = 1.f; st = D; } break;
            case D: v = c.sus + (v - c.sus) * c.dCoef; if (std::fabs (v - c.sus) < 1e-4f) { v = c.sus; st = S; } break;
            case S: v = c.sus; break;
            case R: v *= c.rCoef; if (v < 1e-4f) { v = 0.f; st = Idle; } break;
            default: break;
        }
        return v;
    }
};

// TPT state-variable filter
struct SVF
{
    float s1 = 0.f, s2 = 0.f, a1 = 0.f, a2 = 0.f, a3 = 0.f, k = 1.f;
    void set (float fc, float res, float sr)
    {
        fc = std::min (std::max (fc, 20.f), sr * 0.45f);
        const float g = std::tan (kPi * fc / sr);
        k = 2.f - 1.95f * std::min (std::max (res, 0.f), 1.f);
        a1 = 1.f / (1.f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    inline float lowpass (float x)
    {
        const float v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2.f * v1 - s1; s2 = 2.f * v2 - s2; return v2;
    }
    inline float notch (float x)
    {
        const float v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2.f * v1 - s1; s2 = 2.f * v2 - s2; return x - k * v1;
    }
    void reset() { s1 = s2 = 0.f; }
};

inline float polyBlep (float t, float dt)
{
    if (t < dt)        { t /= dt; return t + t - t * t - 1.f; }
    if (t > 1.f - dt)  { t = (t - 1.f) / dt; return t * t + t + t + 1.f; }
    return 0.f;
}
inline float fastSine (float ph) // ph 0..1
{
    float x = ph * 2.f - 1.f;
    float y = 4.f * x * (1.f - std::fabs (x));
    y = 0.225f * (y * std::fabs (y) - y) + y;
    return -y;
}
inline float osc (int wave, float ph, float dt)
{
    switch (wave)
    {
        case 0: return 2.f * ph - 1.f - polyBlep (ph, dt);
        case 1: { float p2 = ph + 0.5f; if (p2 >= 1.f) p2 -= 1.f;
                  return (ph < 0.5f ? 1.f : -1.f) + polyBlep (ph, dt) - polyBlep (p2, dt); }
        case 2: return 4.f * std::fabs (ph - 0.5f) - 1.f;
        default: return fastSine (ph);
    }
}
inline float softClip (float x) { x = std::min (std::max (x, -3.f), 3.f); return x * (27.f + x * x) / (27.f + 9.f * x * x); }

struct Voice
{
    bool active = false, held = false;
    int note = 0; float pitch = 0.f, vel = 0.f; uint32_t age = 0;
    float ph[kMaxUnison] {}; float subPh = 0.f; double sPos = 0.0; bool sDone = false;
    Env env; SVF f1[2], f2[2];
};

class Engine
{
public:
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        for (auto& v : voices) v = Voice();
        counter = 0; lfoPh = 0.f; nStack = 0; lastNote = -1;
    }
    void setParams (const Params& p, const Quality& q) { P = p; Q = q; }
    void setSample (std::shared_ptr<const Sample> s) { std::atomic_store (&sample, std::move (s)); }

    void noteOn (int note, float vel)
    {
        const int limit = std::max (1, std::min ({ Q.maxVoices, P.poly, kMaxVoices }));
        Voice* pick = nullptr;
        if (P.mono > 0)
        {
            drop (note);
            const bool legato = P.mono == 2 && nStack > 0;
            if (nStack < 32) stack[nStack++] = note;
            for (auto& v : voices) if (v.active)
            {
                if (pick == nullptr && v.held) pick = &v;
            }
            if (pick != nullptr)
            {
                pick->note = note; pick->vel = vel; lastNote = note;
                if (! legato) pick->env.gateOn();
                return;
            }
        }
        for (int i = 0; i < limit; ++i) if (! voices[i].active) { pick = &voices[i]; break; }
        if (! pick) // steal oldest
        {
            uint32_t oldest = 0xffffffffu;
            for (int i = 0; i < limit; ++i) if (voices[i].age < oldest) { oldest = voices[i].age; pick = &voices[i]; }
        }
        *pick = Voice();
        pick->active = true; pick->held = true; pick->note = note; pick->vel = vel; pick->age = ++counter;
        pick->pitch = P.glide > 0.f && lastNote >= 0 ? (float) lastNote : (float) note;
        lastNote = note;
        for (int k = 0; k < kMaxUnison; ++k) pick->ph[k] = (float) ((k * 37 + note * 11) % 97) / 97.f; // spread start phases
        pick->env.gateOn();
    }
    void noteOff (int note)
    {
        if (P.mono > 0)
        {
            drop (note);
            if (nStack > 0)                       // fall back to the previous key that is still down
            {
                for (auto& v : voices) if (v.active && v.held && v.note == note) v.note = stack[nStack - 1];
                return;
            }
        }
        for (auto& v : voices) if (v.active && v.held && v.note == note) { v.held = false; v.env.gateOff(); }
    }
    void allNotesOff() { nStack = 0; for (auto& v : voices) if (v.active) { v.held = false; v.env.gateOff(); } }
    void pitchBend (float semis) { bend = semis; }
    int activeVoices() const { int n = 0; for (auto& v : voices) n += v.active ? 1 : 0; return n; }

    void render (float* L, float* R, int n)
    {
        EnvCoef c;
        c.aInc  = 1.f / (std::max (P.atk, 0.001f) * sr);
        c.dCoef = std::exp (-4.f / (std::max (P.dec, 0.001f) * sr));
        c.rCoef = std::exp (-4.f / (std::max (P.rel, 0.001f) * sr));
        c.sus   = P.sus;
        const auto smp = std::atomic_load (&sample);
        const int ctrl = std::max (Q.ctrlRate, 1);
        for (int i = 0; i < n; i += ctrl)
        {
            const int m = std::min (ctrl, n - i);
            lfoPh += P.lfoRate * (float) m / sr; lfoPh -= std::floor (lfoPh);
            const float lfo = std::sin (2.f * kPi * lfoPh);
            for (auto& v : voices) if (v.active) renderVoice (v, L + i, R + i, m, c, lfo, smp.get());
        }
        const float g = P.vol * P.vol;
        for (int i = 0; i < n; ++i) { L[i] = softClip (L[i] * g); R[i] = softClip (R[i] * g); }
    }

private:
    void drop (int note) { nStack = (int) (std::remove (stack, stack + nStack, note) - stack); }
    void renderVoice (Voice& v, float* L, float* R, int m, const EnvCoef& c, float lfo, const Sample* smp)
    {
        const int nu = std::max (1, std::min (std::min (P.unison, Q.maxUnison), kMaxUnison));
        if (P.glide > 0.001f) v.pitch += ((float) v.note - v.pitch) * (1.f - std::exp (-(float) m / (P.glide * 0.3f * sr)));
        else v.pitch = (float) v.note;
        const float semis = v.pitch - 69.f + P.fine / 100.f + bend;
        const float f0 = 440.f * std::exp2 (semis / 12.f);
        float inc[kMaxUnison], gl[kMaxUnison], gr[kMaxUnison];
        const float norm = 0.35f / std::sqrt ((float) nu);
        for (int k = 0; k < nu; ++k)
        {
            const float pos = nu > 1 ? ((float) k / (float) (nu - 1)) * 2.f - 1.f : 0.f;
            inc[k] = f0 * std::exp2 (pos * std::min (1.5f, P.detune * P.macDet) * 50.f / 1200.f) / sr;
            const float pan = pos * P.spread;                    // -1..1
            const float a = (pan + 1.f) * kPi * 0.25f;
            gl[k] = std::cos (a) * norm * 1.4142f; gr[k] = std::sin (a) * norm * 1.4142f;
        }
        const float subInc = f0 * std::exp2 ((float) P.subOct) / sr;
        const float mod = std::exp2 (std::min (1.f, P.lfoDepth + P.macMotion) * lfo * 2.f);
        float fc1 = P.f1cut * P.macCut * mod * std::exp2 (P.f1env * v.env.v * 4.f);
        v.f1[0].set (fc1, std::min (1.f, P.f1res * P.macRes), sr);
        v.f1[1].a1 = v.f1[0].a1; v.f1[1].a2 = v.f1[0].a2; v.f1[1].a3 = v.f1[0].a3; v.f1[1].k = v.f1[0].k;
        v.f2[0].set (P.f2cut, P.f2res, sr);
        v.f2[1].a1 = v.f2[0].a1; v.f2[1].a2 = v.f2[0].a2; v.f2[1].a3 = v.f2[0].a3; v.f2[1].k = v.f2[0].k;
        const float drv = Q.drive ? 1.f + P.f1drive * 4.f : 1.f;
        const bool doDrive = Q.drive && P.f1drive > 0.01f;
        const float velGain = 0.4f + 0.6f * v.vel;
        const float smix = (smp != nullptr && ! smp->L.empty()) ? P.sampleMix : 0.f;
        const int sN = smp != nullptr ? (int) smp->L.size() : 0;
        const double sInc = smp != nullptr ? (smp->sr / (double) sr) * std::exp2 (((double) (v.pitch - (float) smp->root) + (double) P.sampleTune + (double) P.fine / 100.0 + (double) bend) / 12.0) : 0.0;

        for (int s = 0; s < m; ++s)
        {
            const float e = v.env.tick (c);
            float l = 0.f, r = 0.f;
            for (int k = 0; k < nu; ++k)
            {
                float& p = v.ph[k]; p += inc[k]; if (p >= 1.f) p -= 1.f;
                const float o = osc (P.wave, p, inc[k]);
                l += o * gl[k]; r += o * gr[k];
            }
            if (P.subOn)
            {
                v.subPh += subInc; if (v.subPh >= 1.f) v.subPh -= 1.f;
                const float sb = fastSine (v.subPh) * 0.25f; l += sb; r += sb;
            }
            if (smix > 0.f)
            {
                float sl = 0.f, sr2 = 0.f;
                if (! v.sDone)
                {
                    const int i0 = (int) v.sPos;
                    if (i0 + 1 < sN)
                    {
                        const float fr = (float) (v.sPos - (double) i0);
                        sl  = smp->L[(size_t) i0] + (smp->L[(size_t) i0 + 1] - smp->L[(size_t) i0]) * fr;
                        sr2 = smp->R[(size_t) i0] + (smp->R[(size_t) i0 + 1] - smp->R[(size_t) i0]) * fr;
                        v.sPos += sInc;
                    }
                    else if (P.sampleLoop) v.sPos = 0.0;
                    else v.sDone = true;
                }
                l = l * (1.f - smix) + sl * smix * 0.6f; r = r * (1.f - smix) + sr2 * smix * 0.6f;
            }
            if (P.f1On)
            {
                l = v.f1[0].lowpass (l); r = v.f1[1].lowpass (r);
                if (doDrive) { l = softClip (l * drv); r = softClip (r * drv); }
            }
            if (P.f2On) { l = v.f2[0].notch (l); r = v.f2[1].notch (r); }
            const float g = e * velGain;
            L[s] += l * g; R[s] += r * g;
        }
        if (v.env.st == Env::Idle) v.active = false;
    }

    Voice voices[kMaxVoices];
    int stack[32] {}, nStack = 0, lastNote = -1;
    Params P; Quality Q = qualityFor (1);
    std::shared_ptr<const Sample> sample;
    float sr = 44100.f, lfoPh = 0.f, bend = 0.f; uint32_t counter = 0;
};
} // namespace tr
