#pragma once
// TRANCE effects core: JUCE-free, header-only. Real DSP; every processor is bounded for any parameter value.
// Allocation happens only in prepare(); process paths are lock/alloc free.
#include "Common.h"
#include <vector>
#include <cstring>
namespace trance {

// ---- 2x oversampling (windowed-sinc half-band, 31 taps). Round-trip latency = 15 input samples. ----
struct Oversampler2x {
  static constexpr int N = 31, LAT = 15; float h[N]; float zu[N] = {0}, zd[N] = {0}; int iu = 0, id = 0;
  Oversampler2x() { for (int n = 0; n < N; ++n) { double m = n - (N - 1) / 2.0, sinc = m == 0 ? 0.5 : std::sin(kPi * m * 0.5) / (kPi * m);
      double w = 0.42 - 0.5 * std::cos(2 * kPi * n / (N - 1)) + 0.08 * std::cos(4 * kPi * n / (N - 1)); h[n] = (float)(sinc * w); }
    double s = 0; for (float v : h) s += v; for (float& v : h) v = (float)(v / s); }
  void reset() { std::memset(zu, 0, sizeof zu); std::memset(zd, 0, sizeof zd); iu = id = 0; }
  float fir(float* z, int& i, float x) const { z[i] = x; float y = 0; int k = i; for (int n = 0; n < N; ++n) { y += h[n] * z[k]; if (--k < 0) k = N - 1; } if (++i == N) i = 0; return y; }
  template <class F> float process(float x, F&& f) {                       // x -> upsample -> f at 2x -> downsample
    float a = fir(zu, iu, 2.f * x), b = fir(zu, iu, 0.f);                  // zero-stuffed (gain 2 restores level)
    float ya = f(a), yb = f(b);
    float o = fir(zd, id, ya); fir(zd, id, yb); return o; }                // decimate: keep every 2nd filtered sample
};

// ---- Saturation: tube (asymmetric, even-harmonic) and tape (symmetric soft + HF roll-off). Unity small-signal gain. ----
struct Saturator {
  enum Mode { Tube, Tape } mode = Tube; float driveDb = 6.f, mix = 1.f, toneHz = 14000.f; bool oversample = true;
  Oversampler2x os[2]; DcBlock dc[2]; float lp[2] = {0, 0}, lpA = .5f; std::vector<float> dly[2]; int dpos[2] = {0, 0}; double sr = 48000;
  static constexpr int Latency = Oversampler2x::LAT;
  void prepare(double rate) { sr = rate; for (auto& d : dc) d.prepare(sr); for (auto& d : dly) d.assign(Latency + 1, 0.f); reset(); }
  void reset() { os[0].reset(); os[1].reset(); dc[0].reset(); dc[1].reset(); lp[0] = lp[1] = 0; dpos[0] = dpos[1] = 0; for (auto& d : dly) std::fill(d.begin(), d.end(), 0.f); }
  int latency() const { return oversample ? Latency : 0; }
  void process(float* L, float* R, int n) {
    const float drive = std::exp2(clampf(driveDb, 0.f, 36.f) / 6.02f), bias = mode == Tube ? .18f : 0.f;
    const float sg = drive * (1.f - std::tanh(bias) * std::tanh(bias));       // small-signal slope -> gain compensation
    lpA = 1.f - std::exp(-2.f * (float)kPi * clampf(toneHz, 500.f, 20000.f) / (float)(sr * (oversample ? 1 : 1)));
    const float m = clampf(mix, 0.f, 1.f); float* ch[2] = {L, R};
    for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) {
      float x = ch[c][i];
      auto sat = [&](float u) { return mode == Tube ? (std::tanh(drive * u + bias) - std::tanh(bias)) / sg : std::tanh(drive * u) / drive; };
      float y = oversample ? os[c].process(x, sat) : sat(x);
      if (mode == Tape) { lp[c] += lpA * (y - lp[c]); lp[c] = flushDenormal(lp[c]); y = lp[c]; }
      y = dc[c].process(y);
      // parallel mix: dry is delayed by the oversampler latency so the two paths stay phase aligned
      float d = x; if (oversample) { auto& b = dly[c]; int& q = dpos[c]; b[q] = x; q = (q + 1) % (Latency + 1); d = b[q]; }   // oldest sample = x delayed by Latency
      ch[c][i] = d + m * (y - d);
    }
  }
};

// ---- Modulated delay line with cubic interpolation ----
struct DelayLine {
  std::vector<float> b; int w = 0, mask = 0;
  void prepare(int maxSamples) { int n = 1; while (n < maxSamples + 8) n <<= 1; b.assign(n, 0.f); mask = n - 1; w = 0; }
  void clear() { std::fill(b.begin(), b.end(), 0.f); w = 0; }
  void push(float x) { b[w] = x; w = (w + 1) & mask; }
  float read(float d) const {                                              // d = delay in samples (>= 1)
    float p = (float)w - 1.f - d; int i = (int)std::floor(p); float f = p - i;
    float y0 = b[(i - 1) & mask], y1 = b[i & mask], y2 = b[(i + 1) & mask], y3 = b[(i + 2) & mask];
    float c1 = .5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.f * y2 - .5f * y3, c3 = .5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * f + c2) * f + c1) * f + y1; }
};
struct OnePoleHp { float a = .99f, x1 = 0, y1 = 0; void set(float hz, double sr) { a = std::exp(-2.f * (float)kPi * hz / (float)sr); }
  float process(float x) { float y = a * (y1 + x - x1); x1 = x; y1 = flushDenormal(y); return y; } void reset() { x1 = y1 = 0; } };

// ---- Chorus / Ensemble: 1-6 LFO-spaced voices per side. Wet is high-passed so bass stays mono-compatible. ----
struct Chorus {
  float rateHz = .8f, depthMs = 3.f, delayMs = 14.f, mix = .4f, wetHpHz = 200.f; int voices = 3;
  DelayLine d[2]; OnePoleHp hp[2], hp2[2]; double sr = 48000; float ph = 0;
  void prepare(double rate) { sr = rate; for (auto& x : d) x.prepare((int)(sr * .06)); reset(); }
  void reset() { for (auto& x : d) x.clear(); hp[0].reset(); hp[1].reset(); hp2[0].reset(); hp2[1].reset(); ph = 0; }
  void process(float* L, float* R, int n) {
    int V = std::max(1, std::min(voices, 6)); float dm = clampf(depthMs, 0.f, 8.f), bm = clampf(delayMs, 4.f, 40.f), m = clampf(mix, 0.f, 1.f);
    hp[0].set(wetHpHz, sr); hp[1].set(wetHpHz, sr); hp2[0].set(wetHpHz, sr); hp2[1].set(wetHpHz, sr); float inc = clampf(rateHz, .02f, 8.f) / (float)sr, g = 1.f / std::sqrt((float)V);
    for (int i = 0; i < n; ++i) {
      d[0].push(L[i]); d[1].push(R[i]); ph += inc; if (ph >= 1.f) ph -= 1.f; float wl = 0, wr = 0;
      for (int v = 0; v < V; ++v) { float p = ph + (float)v / V;
        float md0 = (bm + dm * std::sin(6.2831853f * p)) * .001f * (float)sr, md1 = (bm + dm * std::sin(6.2831853f * (p + .5f / V))) * .001f * (float)sr;
        float pan = V == 1 ? 0.f : (2.f * v / (V - 1) - 1.f), gl = std::sqrt(.5f * (1.f - pan)), gr = std::sqrt(.5f * (1.f + pan));
        float sl = d[0].read(md0), sr_ = d[1].read(md1); wl += (sl * gl + sr_ * (1.f - gl * .5f) * .35f) ; wr += (sr_ * gr + sl * (1.f - gr * .5f) * .35f); }
      wl = hp2[0].process(hp[0].process(wl * g)); wr = hp2[1].process(hp[1].process(wr * g));
      L[i] = L[i] * (1.f - .5f * m) + wl * m; R[i] = R[i] * (1.f - .5f * m) + wr * m; }
  }
};

// ---- Tape delay: wow/flutter modulated read, tone LP + soft saturation + DC block inside the loop. Feedback capped at 0.92. ----
struct TapeDelay {
  float timeMs = 340.f, feedback = .4f, toneHz = 3500.f, wow = .3f, mix = .25f, spread = 1.12f, satDb = 6.f; // R time = L time * spread
  DelayLine d[2]; float lp[2] = {0, 0}; DcBlock dc[2]; double sr = 48000; float p1 = 0, p2 = 0, nz = 0, nzT = 0; Rng rng; unsigned nzc = 0;   // nzc: running counter (block-size independent)
  void prepare(double rate) { sr = rate; for (auto& x : d) x.prepare((int)(sr * 2.6)); dc[0].prepare(sr); dc[1].prepare(sr); reset(); }
  void reset() { for (auto& x : d) x.clear(); lp[0] = lp[1] = 0; dc[0].reset(); dc[1].reset(); p1 = p2 = nz = nzT = 0; nzc = 0; }
  void process(float* L, float* R, int n) {
    float fb = clampf(feedback, 0.f, .92f), tms = clampf(timeMs, 20.f, 1500.f), m = clampf(mix, 0.f, 1.f), w = clampf(wow, 0.f, 1.f);
    float a = 1.f - std::exp(-2.f * (float)kPi * clampf(toneHz, 500.f, 16000.f) / (float)sr), dr = std::exp2(clampf(satDb, 0.f, 24.f) / 6.02f);
    float* ch[2] = {L, R};
    for (int i = 0; i < n; ++i) {
      p1 += .55f / (float)sr; if (p1 >= 1.f) p1 -= 1.f; p2 += 6.3f / (float)sr; if (p2 >= 1.f) p2 -= 1.f;
      if ((nzc++ & 63u) == 0u) nzT = rng.bi();
      nz += (nzT - nz) * .0004f;
      float mod = w * (.0011f * std::sin(6.2831853f * p1) + .00018f * std::sin(6.2831853f * p2) + .0006f * nz);   // seconds of timing wobble
      for (int c = 0; c < 2; ++c) {
        float dly = (tms * (c ? spread : 1.f) * .001f + mod) * (float)sr; dly = clampf(dly, 2.f, (float)(d[c].mask - 8));
        float e = d[c].read(dly); e = std::tanh(dr * e) / dr; lp[c] += a * (e - lp[c]); lp[c] = flushDenormal(lp[c]);
        float f = dc[c].process(lp[c]); float in = ch[c][i]; d[c].push(in + fb * f); ch[c][i] = in + m * f; }
    }
  }
};

// ---- Reverb: 8-line feedback delay network (orthogonal Hadamard), 4 input allpasses, per-line HF damping, slow modulation ----
struct Reverb {
  float rt60 = 2.2f, hfDamp = .5f, size = 1.f, preMs = 18.f, mix = .3f, modDepth = .3f, lowCutHz = 120.f;
  static constexpr int NL = 8;
  std::vector<float> line[NL]; int len[NL], pos[NL]; float lpS[NL]; double sr = 48000; std::vector<float> pre[2]; int pw = 0;
  struct Ap { std::vector<float> b; int i = 0, n = 1; float g = .6f; void init(int N) { n = N; b.assign(N, 0.f); i = 0; } float proc(float x) { float z = b[i]; float y = z - g * x; b[i] = x + g * z; if (++i == n) i = 0; return y; } } ap[2][4];
  float lph = 0; OnePoleHp hpIn; DcBlock dco[2];
  void prepare(double rate) { sr = rate; static const int base[NL] = {1087, 1283, 1433, 1559, 1693, 1847, 1993, 2137};
    for (int k = 0; k < NL; ++k) { int mx = (int)(base[k] * (sr / 44100.0) * 2.1) + 64; line[k].assign(mx, 0.f); }
    pre[0].assign((int)(sr * .25) + 4, 0.f); pre[1] = pre[0]; static const int apl[4] = {142, 107, 379, 277};
    for (int c = 0; c < 2; ++c) for (int k = 0; k < 4; ++k) ap[c][k].init((int)(apl[k] * (sr / 44100.0) * (c ? 1.07 : 1.0)) + 1);
    dco[0].prepare(sr); dco[1].prepare(sr); reset(); }
  void reset() { for (int k = 0; k < NL; ++k) { std::fill(line[k].begin(), line[k].end(), 0.f); pos[k] = 0; lpS[k] = 0; } for (auto& p : pre) std::fill(p.begin(), p.end(), 0.f); pw = 0; lph = 0; hpIn.reset(); dco[0].reset(); dco[1].reset(); for (auto& a : ap) for (auto& x : a) { std::fill(x.b.begin(), x.b.end(), 0.f); x.i = 0; } }
  void process(float* L, float* R, int n) {
    static const int base[NL] = {1087, 1283, 1433, 1559, 1693, 1847, 1993, 2137};
    float sz = clampf(size, .4f, 2.f), T = clampf(rt60, .1f, 30.f), m = clampf(mix, 0.f, 1.f), md = clampf(modDepth, 0.f, 1.f);
    float g[NL], damp = clampf(hfDamp, 0.f, 1.f), lpa = 1.f - std::exp(-2.f * (float)kPi * (14000.f * (1.f - .9f * damp)) / (float)sr);
    float mnow[NL]; for (int k = 0; k < NL; ++k) { len[k] = std::max(16, (int)(base[k] * (float)(sr / 44100.0) * sz)); g[k] = std::pow(10.f, -3.f * len[k] / ((float)sr * T)); }
    hpIn.set(lowCutHz, sr); int pd = std::min((int)(clampf(preMs, 0.f, 200.f) * .001f * (float)sr), (int)pre[0].size() - 2); const float inv = 1.f / std::sqrt((float)NL);
    for (int i = 0; i < n; ++i) {
      float inL = L[i], inR = R[i], mono = hpIn.process(.5f * (inL + inR));
      pre[0][pw] = mono; int pr = pw - pd; if (pr < 0) pr += (int)pre[0].size(); float x = pre[0][pr]; pw = (pw + 1) % (int)pre[0].size();
      float aL = x, aR = x; for (int k = 0; k < 4; ++k) { aL = ap[0][k].proc(aL); aR = ap[1][k].proc(aR); }
      lph += .23f / (float)sr; if (lph >= 1.f) lph -= 1.f;
      float v[NL];
      for (int k = 0; k < NL; ++k) { float mod = md * 6.f * std::sin(6.2831853f * (lph * (1.f + .13f * k) + k * .125f));   // up to +-6 samples
        float rp = (float)pos[k] - (float)len[k] - mod * (k & 1 ? 1.f : -1.f), rf = rp - std::floor(rp); int ri = (int)std::floor(rp); int N = (int)line[k].size();
        int i0 = ((ri % N) + N) % N, i1 = (i0 + 1) % N; v[k] = line[k][i0] * (1.f - rf) + line[k][i1] * rf; (void)mnow; }
      // Hadamard 8x8 (fast Walsh), scaled to unity gain -> lossless mixing, all loss is in g[] and damping
      for (int s = 1; s < NL; s <<= 1) for (int a0 = 0; a0 < NL; a0 += s << 1) for (int j = a0; j < a0 + s; ++j) { float u = v[j], w2 = v[j + s]; v[j] = u + w2; v[j + s] = u - w2; }
      float oL = 0, oR = 0;
      for (int k = 0; k < NL; ++k) { float y = v[k] * .35355339f; y *= g[k]; lpS[k] += lpa * (y - lpS[k]); lpS[k] = flushDenormal(lpS[k]); y = lpS[k];
        float inj = (k & 1) ? aR : aL; line[k][pos[k]] = flushDenormal(y + inj * .5f); if (++pos[k] >= (int)line[k].size()) pos[k] = 0;
        float tap = line[k][(pos[k] + (int)line[k].size() - 1 - (len[k] / 3)) % (int)line[k].size()] ; (void)tap;
        ((k & 1) ? oR : oL) += y * ((k & 2) ? -1.f : 1.f); }
      oL = dco[0].process(oL * inv * 2.f); oR = dco[1].process(oR * inv * 2.f);
      L[i] = inL * (1.f - m * .5f) + oL * m; R[i] = inR * (1.f - m * .5f) + oR * m; }
  }
};

// ---- Stereo imager: mid/side width; side is high-passed (4th-order Butterworth) so bass stays mono. ----
struct Biquad { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
  void hp(float hz, double sr) { float w = 2.f * (float)kPi * clampf(hz, 10.f, (float)sr * .45f) / (float)sr, c = std::cos(w), al = std::sin(w) / (2.f * .70710678f), a0 = 1.f + al;
    b0 = (1.f + c) * .5f / a0; b1 = -(1.f + c) / a0; b2 = b0; a1 = -2.f * c / a0; a2 = (1.f - al) / a0; }
  float process(float x) { float y = b0 * x + z1; z1 = flushDenormal(b1 * x - a1 * y + z2); z2 = flushDenormal(b2 * x - a2 * y); return y; }
  void reset() { z1 = z2 = 0; } };
struct Imager {
  float width = 1.2f, monoBelowHz = 140.f; Biquad h1, h2; double sr = 48000;
  void prepare(double rate) { sr = rate; h1.reset(); h2.reset(); }
  void process(float* L, float* R, int n) {
    h1.hp(monoBelowHz, sr); h2.hp(monoBelowHz, sr); float w = clampf(width, 0.f, 2.f);
    for (int i = 0; i < n; ++i) { float m = .5f * (L[i] + R[i]), s = h2.process(h1.process(.5f * (L[i] - R[i]))) * w; L[i] = m + s; R[i] = m - s; }
  }
};

// ---- Serial chain with per-block bypass, global wet/dry and gain. Latency = saturator latency (report to host). ----
struct FxChain {
  Saturator sat; Chorus chorus; TapeDelay delay; Reverb reverb; Imager imager;
  bool bypass = false, satOn = true, chorusOn = true, delayOn = true, reverbOn = true, imagerOn = true; float outDb = 0.f;
  std::vector<float> dL, dR; int dw = 0, dn = 1;
  void prepare(double sr) { sat.prepare(sr); chorus.prepare(sr); delay.prepare(sr); reverb.prepare(sr); imager.prepare(sr); dn = Saturator::Latency + 1; dL.assign(dn, 0.f); dR.assign(dn, 0.f); dw = 0; }
  void reset() { sat.reset(); chorus.reset(); delay.reset(); reverb.reset(); imager.prepare(imager.sr); std::fill(dL.begin(), dL.end(), 0.f); std::fill(dR.begin(), dR.end(), 0.f); }
  int latency() const { return bypass ? 0 : (satOn ? sat.latency() : 0); }
  void process(float* L, float* R, int n) {
    if (bypass) return;
    if (satOn) sat.process(L, R, n);
    if (chorusOn) chorus.process(L, R, n);
    if (delayOn) delay.process(L, R, n);
    if (reverbOn) reverb.process(L, R, n);
    if (imagerOn) imager.process(L, R, n);
    float g = std::exp2(outDb / 6.02f); if (g != 1.f) for (int i = 0; i < n; ++i) { L[i] *= g; R[i] *= g; }
  }
};
} // namespace trance
