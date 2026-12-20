#pragma once
#include "Oscillator.h"
#include "Filter.h"
#include "Envelope.h"
namespace trance {
constexpr int kMaxVoices = 32, kMaxUnison = 7;

struct Params {                       // plain data; the plugin copies atomics into this once per block
  Wave wave = Wave::Saw; float pulseWidth = .5f;
  int unison = 3; float detuneCents = 12.f, stereoSpread = .7f, drift = .15f;
  FilterType filter = FilterType::LP; float cutoffHz = 2500.f, resonance = .25f, drive = 1.f;
  float envAmtOct = 3.f, keyTrack = .5f;
  float aA = .01f, aD = .3f, aS = .8f, aR = .5f;     // amp env
  float fA = .01f, fD = .4f, fS = .3f, fR = .5f;     // filter env
  float subLevel = 0.f; Wave subWave = Wave::Sine; float noiseLevel = 0.f;       // sub is one octave down
  float lfoRate = .3f, lfoCutOct = 0.f;                                          // shared free-running LFO -> cutoff (octaves)
  float master = .5f; float bendRangeSemis = 2.f;
  // --- added for expressive leads (all defaults are neutral: existing patches render identically) ---
  Wave wave2 = Wave::Triangle; float osc2Level = 0.f, osc2Cents = 6.f;           // 2nd oscillator per unison voice (level 0 = off)
  float vibRateHz = 0.f, vibCents = 0.f, vibDelaySec = 0.f, vibFadeSec = .3f;    // per-voice vibrato; depth fades in after the delay
  float atVibCents = 0.f, atCutOct = 0.f;                                        // channel aftertouch -> extra vibrato cents / cutoff octaves
  bool mono = false, legato = true; float glideSec = 0.f;                        // mono voice mode, legato (no envelope retrigger), portamento time (to 99%)
};

struct Voice {
  Osc osc[kMaxUnison], osc2[kMaxUnison], sub; float detune[kMaxUnison], pan[kMaxUnison], driftPh[kMaxUnison], driftInc[kMaxUnison];
  SVF svf[2]; Ladder lad[2]; Adsr ampEnv, fltEnv; DcBlock dc[2];
  int note = -1, pendNote = -1; float vel = 0, pendVel = 0; uint64_t age = 0; bool held = false, sustained = false;
  float stealGain = 1.f; bool stealing = false; float lastCut = -1;
  float pitch = 60.f, targetPitch = 60.f, vibPh = 0.f, vibNow = 0.f; uint64_t vibAge = 0, ctl = 0; bool mono = false;
  bool active() const { return ampEnv.active(); }
};

class SynthCore {
public:
  void prepare(double sampleRate) {
    sr = sampleRate; stealStep = 1.f / (float)(sr * 0.004);
    for (auto& v : voices) { v.ampEnv.prepare(sr); v.fltEnv.prepare(sr); v.dc[0].prepare(sr); v.dc[1].prepare(sr); }
    lfoPh = 0; bend.prepare(sr, 5.f); bend.reset(0); pressure.prepare(sr, 20.f); pressure.reset(0); monoN = 0; havePitch = false; allNotesOff(true);
  }
  Params p;
  void noteOn(int n, float vel) {
    if (p.mono) { monoPush(n); Voice* m = monoVoice();
      if (m && p.legato) { glideTo(*m, n, vel); return; } }     // legato: same voice, same envelopes, pitch glides to the new note
    Voice* v = nullptr;
    for (auto& x : voices) if (x.note == n && !x.stealing) { v = &x; break; }     // retrigger same note
    if (!v) for (auto& x : voices) if (!x.active()) { v = &x; break; }
    if (!v) v = pickVictim();
    ++counter;
    if (v->active()) { v->stealing = true; v->pendNote = n; v->pendVel = vel; return; }
    start(*v, n, vel);
  }
  void noteOff(int n) {
    if (p.mono) { bool wasTop = monoN > 0 && monoStack[monoN - 1] == n; monoRemove(n); Voice* m = monoVoice();
      if (m && wasTop && monoN > 0) { glideTo(*m, monoStack[monoN - 1], m->vel); return; }   // fall back to the previous held note, no retrigger
      if (m && monoN == 0) { m->held = false; m->ampEnv.noteOff(); m->fltEnv.noteOff(); }
      return; }
    for (auto& v : voices) if (v.note == n && !v.stealing && v.held) { v.held = false; if (sustain) v.sustained = true; else v.ampEnv.noteOff(), v.fltEnv.noteOff(); }
    for (auto& v : voices) if (v.stealing && v.pendNote == n) v.pendNote = -1;
  }
  // Output stage: transparent below 0.7, smooth knee above, hard-bounded at 1.0. Call once on the final mix.
  static void finalize(float* L, float* R, int n) {
    auto f = [](float x) { float a = std::fabs(x); if (a < .7f) return x; float y = .7f + .3f * std::tanh((a - .7f) / .3f); return x < 0 ? -y : y; };
    for (int i = 0; i < n; ++i) { L[i] = f(L[i]); R[i] = f(R[i]); } }
  void setSustain(bool on) { sustain = on; if (!on) for (auto& v : voices) if (v.sustained) { v.sustained = false; v.ampEnv.noteOff(); v.fltEnv.noteOff(); } }
  void setPitchBend(float n11) { bend.set(clampf(n11, -1.f, 1.f)); }
  void setAftertouch(float v01) { pressure.set(clampf(v01, 0.f, 1.f)); }   // channel pressure
  void allNotesOff(bool hard = false) { for (auto& v : voices) { if (hard) { v.ampEnv.kill(); v.fltEnv.kill(); v.note = -1; v.stealing = false; v.pendNote = -1; } else { v.ampEnv.noteOff(); v.fltEnv.noteOff(); } v.held = v.sustained = false; } monoN = 0; }
  int activeVoices() const { int c = 0; for (auto& v : voices) c += v.active(); return c; }

  // Adds into L/R (caller clears). Real-time safe: no allocation, no locks.
  void render(float* L, float* R, int n) {
    // Work in chunks aligned to an absolute 16-sample grid so controller smoothing (bend, aftertouch) and the LFO are
    // sampled at the same instants whatever block size the host uses.
    int done = 0;
    while (done < n) {
      int len = std::min(n - done, 16 - chunkPos);
      for (auto& v : voices) if (v.active()) renderVoice(v, L + done, R + done, len);
      lfoPh += (double)len * p.lfoRate / sr; lfoPh -= std::floor(lfoPh);
      chunkPos += len; if (chunkPos == 16) { chunkPos = 0; for (int i = 0; i < 16; ++i) { bend.next(); pressure.next(); } }   // controllers step once per absolute 16-sample cell
      done += len;
    }
  }
private:
  double sr = 44100, lfoPh = 0; float stealStep = .01f; bool sustain = false; uint64_t counter = 0; Smoother bend, pressure; Rng rng;
  int chunkPos = 0; int monoStack[16]; int monoN = 0; float lastPitch = 60.f; bool havePitch = false;
  Voice voices[kMaxVoices];
  void monoPush(int n) { monoRemove(n); if (monoN == 16) { for (int i = 1; i < 16; ++i) monoStack[i - 1] = monoStack[i]; --monoN; } monoStack[monoN++] = n; }
  void monoRemove(int n) { int j = 0; for (int i = 0; i < monoN; ++i) if (monoStack[i] != n) monoStack[j++] = monoStack[i]; monoN = j; }
  Voice* monoVoice() { for (auto& v : voices) if (v.mono && v.held && !v.stealing && v.active()) return &v; return nullptr; }
  void glideTo(Voice& v, int n, float vel) {
    v.note = n; v.targetPitch = (float)n; v.vel = vel; v.held = true;
    if (p.glideSec <= 0.f) v.pitch = (float)n;
    if (v.ampEnv.stage == Adsr::Release) { v.ampEnv.noteOn(); v.fltEnv.noteOn(); }   // re-gate from the current level (no jump)
  }
  Voice* pickVictim() {          // prefer releasing voices (quietest), else oldest
    Voice* best = nullptr; float bl = 9.f;
    for (auto& v : voices) if (!v.held && !v.sustained && v.ampEnv.level < bl) { bl = v.ampEnv.level; best = &v; }
    if (best) return best;
    best = &voices[0]; for (auto& v : voices) if (v.age < best->age) best = &v; return best; }
  void start(Voice& v, int n, float vel) {
    v.note = n; v.vel = vel; v.age = counter; v.held = true; v.sustained = false; v.stealing = false; v.stealGain = 1.f; v.pendNote = -1;
    int u = std::max(1, std::min(p.unison, kMaxUnison));
    for (int i = 0; i < kMaxUnison; ++i) {
      float pos = u == 1 ? 0.f : (2.f * i / (u - 1) - 1.f);              // -1..1
      v.detune[i] = pos; v.pan[i] = pos; v.osc[i].reset(rng.uni());
      v.driftPh[i] = rng.uni(); v.driftInc[i] = (0.05f + 0.25f * rng.uni()) / (float)sr; }
    for (int i = 0; i < kMaxUnison; ++i) v.osc2[i].reset(rng.uni());
    v.mono = p.mono; v.vibAge = 0; v.vibPh = 0; v.vibNow = 0; v.ctl = 0;
    v.targetPitch = (float)n; v.pitch = (p.mono && p.glideSec > 0.f && havePitch) ? lastPitch : (float)n;
    v.sub.reset(0); v.svf[0].reset(); v.svf[1].reset(); v.lad[0].reset(); v.lad[1].reset(); v.dc[0].reset(); v.dc[1].reset(); v.lastCut = -1;
    v.ampEnv.setParams(p.aA, p.aD, p.aS, p.aR); v.fltEnv.setParams(p.fA, p.fD, p.fS, p.fR);
    v.ampEnv.level = 0; v.fltEnv.level = 0; v.ampEnv.noteOn(); v.fltEnv.noteOn(); }
  void renderVoice(Voice& v, float* L, float* R, int n) {
    const int u = std::max(1, std::min(p.unison, kMaxUnison));
    const float norm = 1.f / std::sqrt((float)u), velG = 0.25f + 0.75f * v.vel;
    float baseHz = midiToHz(v.pitch);
    const float glideC = p.glideSec > 0.f ? 1.f - std::exp(-4.6f * 16.f / (float)(sr * p.glideSec)) : 1.f;
    for (int i = 0; i < n; ++i) {
      if (!v.active()) break;
      float amp = v.ampEnv.next(), fe = v.fltEnv.next();
      if ((v.ctl++ & 15) == 0) {                                   // 3 kHz control tick (sample-counted, so identical for any block size)
        if (v.pitch != v.targetPitch) { v.pitch += glideC * (v.targetPitch - v.pitch); if (std::fabs(v.targetPitch - v.pitch) < 1e-3f) v.pitch = v.targetPitch; baseHz = midiToHz(v.pitch); }
        float depth = p.vibCents + p.atVibCents * pressure.v;
        if (depth > 0.f && p.vibRateHz > 0.f) {
          float t = (float)((double)v.vibAge / sr) - p.vibDelaySec, g = t <= 0.f ? 0.f : std::min(1.f, t / std::max(p.vibFadeSec, 1e-3f));
          v.vibPh += 16.f * p.vibRateHz / (float)sr; v.vibPh -= std::floor(v.vibPh);
          v.vibNow = depth * g * std::sin(6.2831853f * v.vibPh);
        } else v.vibNow = 0.f;
        if (v.mono) { lastPitch = v.pitch; havePitch = true; }
      }
      ++v.vibAge;
      float semis = bend.v * p.bendRangeSemis;
      float l = 0, r = 0;
      for (int k = 0; k < u; ++k) {
        v.driftPh[k] += v.driftInc[k]; if (v.driftPh[k] >= 1.f) v.driftPh[k] -= 1.f;
        float dr = p.drift * 4.f * std::sin(6.2831853f * v.driftPh[k]);           // cents
        float cents = v.detune[k] * p.detuneCents + dr + v.vibNow;
        double inc = (double)baseHz * std::exp2((semis + cents / 100.f) / 12.f) / sr;
        if (inc > 0.45) inc = 0.45;
        float s = v.osc[k].next(p.wave, inc, clampf(p.pulseWidth, .05f, .95f));
        if (p.osc2Level > 0.f) { double i2 = std::min(0.45, inc * std::exp2((double)p.osc2Cents / 1200.0)); s += p.osc2Level * v.osc2[k].next(p.wave2, i2, clampf(p.pulseWidth, .05f, .95f)); }
        float pan = v.pan[k] * p.stereoSpread, gl = std::sqrt(.5f * (1.f - pan)), gr = std::sqrt(.5f * (1.f + pan));
        l += s * gl; r += s * gr; }
      l *= norm; r *= norm;
      if (p.subLevel > 0.f) { float sb = v.sub.next(p.subWave, (double)baseHz * .5 * std::exp2((semis + v.vibNow / 100.f) / 12.f) / sr, .5f) * p.subLevel; l += sb; r += sb; }
      if (p.noiseLevel > 0.f) { float nz = rng.bi() * p.noiseLevel; l += nz; r += rng.bi() * p.noiseLevel; }
      // control-rate cutoff update (every 16 samples) keeps tan() cost off the per-sample path
      if ((((chunkPos + i) & 15) == 0) || v.ctl == 1) {   // absolute 16-sample grid (host block size independent); also on a voice's first sample
        float lfo = std::sin(6.2831853f * (float)(lfoPh + (double)i * p.lfoRate / sr));
        float oct = p.lfoCutOct * lfo + p.envAmtOct * fe + p.keyTrack * (v.pitch - 60.f) / 12.f + p.atCutOct * pressure.v;
        float hz = clampf(p.cutoffHz * std::exp2(oct), 20.f, (float)sr * 0.45f);
        if (p.filter == FilterType::Ladder) { v.lad[0].set(hz, p.resonance, sr); v.lad[1].G = v.lad[0].G; v.lad[1].k = v.lad[0].k; }
        else { v.svf[0].set(hz, p.resonance, sr); v.svf[1].g = v.svf[0].g; v.svf[1].k = v.svf[0].k; v.svf[1].a1 = v.svf[0].a1; v.svf[1].a2 = v.svf[0].a2; v.svf[1].a3 = v.svf[0].a3; } }
      if (p.filter == FilterType::Ladder) { l = v.lad[0].process(l, p.drive) * 1.3f; r = v.lad[1].process(r, p.drive) * 1.3f; }
      else { l = v.svf[0].process(std::tanh(p.drive * l), p.filter); r = v.svf[1].process(std::tanh(p.drive * r), p.filter); }
      l = v.dc[0].process(l); r = v.dc[1].process(r);
      float g = amp * velG * p.master;
      if (v.stealing) { v.stealGain -= stealStep; if (v.stealGain <= 0.f) { int pn = v.pendNote; float pv = v.pendVel; v.ampEnv.kill(); v.stealing = false; v.note = -1; if (pn >= 0) start(v, pn, pv); continue; } g *= v.stealGain; }
      L[i] += l * g; R[i] += r * g;
    }
    if (!v.ampEnv.active() && !v.stealing) v.note = -1;
  }
};
} // namespace trance
