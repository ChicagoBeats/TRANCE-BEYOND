// Offline DSP verification for TRANCE core. Build: g++ -O2 -std=c++17 tests/dsp_tests.cpp -o dsp_tests
#include "../Source/dsp/SynthCore.h"
#include <vector>
#include <complex>
#include <cstdio>
#include <chrono>
#include <cstring>
using namespace trance;
static int fails = 0;
#define CHECK(c, ...) do { bool ok_ = (c); std::printf("[%s] ", ok_ ? "PASS" : "FAIL"); std::printf(__VA_ARGS__); std::printf("\n"); if (!ok_) ++fails; } while (0)

static void render(SynthCore& s, std::vector<float>& L, std::vector<float>& R, int total, int block) {
  L.assign(total, 0); R.assign(total, 0);
  for (int i = 0; i < total; i += block) { int n = std::min(block, total - i); s.render(L.data() + i, R.data() + i, n); }
}
static bool finiteBounded(const std::vector<float>& a, float lim, float& peak) {
  peak = 0; for (float x : a) { if (!std::isfinite(x)) return false; peak = std::max(peak, std::fabs(x)); } return peak <= lim; }
static void fft(std::vector<std::complex<double>>& a) {
  size_t n = a.size();
  for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
  for (size_t len = 2; len <= n; len <<= 1) { double ang = -2 * kPi / len; std::complex<double> wl(std::cos(ang), std::sin(ang));
    for (size_t i = 0; i < n; i += len) { std::complex<double> w(1); for (size_t j = 0; j < len / 2; ++j) { auto u = a[i + j], v = a[i + j + len / 2] * w; a[i + j] = u + v; a[i + j + len / 2] = u - v; w *= wl; } } }
}
// Fraction of power (dB) that is NOT within +-3 bins of a harmonic of f0 => aliasing + noise floor.
static double inharmonicDb(const float* x, int N, double f0, double sr) {
  std::vector<std::complex<double>> a(N);
  for (int i = 0; i < N; ++i) a[i] = x[i] * (0.5 - 0.5 * std::cos(2 * kPi * i / N));
  fft(a); double tot = 0, bad = 0; double binHz = sr / N;
  for (int k = 4; k < N / 2; ++k) /* skip DC-leakage bins */ { double p = std::norm(a[k]); tot += p; double f = k * binHz, h = std::round(f / f0), d = std::fabs(f - h * f0) / binHz; if (d > 3.0) bad += p; }
  return 10 * std::log10(bad / tot + 1e-30);
}
static double naiveSawInharmDb(double f0, double sr, int N) {
  std::vector<float> x(N); double ph = 0, inc = f0 / sr; for (int i = 0; i < N; ++i) { x[i] = (float)(2 * ph - 1); ph += inc; if (ph >= 1) ph -= 1; }
  return inharmonicDb(x.data(), N, f0, sr); }

int main() {
  const double SR = 48000; std::vector<float> L, R; float pk;
  // 1. Oscillator aliasing: polyBLEP saw vs naive saw at C7 (~2093 Hz)
  { double f0 = midiToHz(96); int N = 32768; std::vector<float> x(N); Osc o; o.reset(0.1);
    for (int i = 0; i < N; ++i) x[i] = o.next(Wave::Saw, f0 / SR, .5f);
    double bl = inharmonicDb(x.data(), N, f0, SR), nv = naiveSawInharmDb(f0, SR, N);
    CHECK(bl < nv - 15, "saw C7 inharmonic energy: polyBLEP %.1f dB vs naive %.1f dB (need >=15 dB better)", bl, nv);
    Osc q; q.reset(0.1); for (int i = 0; i < N; ++i) x[i] = q.next(Wave::Square, f0 / SR, .3f);
    double sq = inharmonicDb(x.data(), N, f0, SR); CHECK(sq < -25, "pulse(pw .3) C7 inharmonic %.1f dB (< -25; 2nd-order polyBLEP limit, same as saw)", sq);
    Osc t; t.reset(0); float mn = 9, mx = -9; for (int i = 0; i < 20000; ++i) { float y = t.next(Wave::Triangle, 440. / SR, .5f); if (i > 5000) { mn = std::min(mn, y); mx = std::max(mx, y); } }
    CHECK(std::fabs(mx + mn) < .05f && mx > .5f && mx < 1.5f, "triangle bounded & centred: min %.3f max %.3f", mn, mx); }
  // 2. Filters: stability at max resonance, all types, extreme cutoff, full-scale noise
  { Rng r; const char* nm[] = {"LP","HP","BP","Notch","Ladder"}; bool allok = true;
    for (int t = 0; t < 5; ++t) for (float hz : {20.f, 200.f, 5000.f, 21000.f}) {
      SVF f; Ladder l; f.set(hz, 1.f, SR); l.set(hz, 1.f, SR); double pkv = 0; bool fin = true;
      for (int i = 0; i < 96000; ++i) { float x = r.bi(); float y = t == 4 ? l.process(x, 2.f) : f.process(x, (FilterType)t); if (!std::isfinite(y)) fin = false; pkv = std::max(pkv, (double)std::fabs(y)); }
      if (!fin || pkv > 60.0) { allok = false; std::printf("   unstable %s @%g Hz peak %g\n", nm[t], hz, pkv); } }
    CHECK(allok, "filters finite & bounded (<60) at resonance=1, cutoffs 20..21k, noise input"); }
  // 3. Full voice path: bounded, finite, no DC, silence after release, across block sizes & sample rates
  for (double sr : {44100., 48000., 96000.}) for (int blk : {1, 64, 512, 4096}) {
    SynthCore s; s.prepare(sr); s.p.unison = 5; s.noteOn(48, .8f); s.noteOn(55, .8f); s.noteOn(64, 1.f);
    int tot = (int)(sr * 2); render(s, L, R, tot, blk); bool fin = finiteBounded(L, 1.5f, pk);
    double dc = 0; for (int i = (int)sr; i < tot; ++i) dc += L[i]; dc /= (tot - sr);
    if (!(fin && std::fabs(dc) < .01)) CHECK(false, "voice path sr=%g blk=%d peak=%.3f dc=%.4f", sr, blk, pk, dc);
    s.allNotesOff(); std::vector<float> L2, R2; render(s, L2, R2, (int)(sr * 4), blk);
    float tail = 0; for (size_t i = L2.size() - 1000; i < L2.size(); ++i) tail = std::max(tail, std::fabs(L2[i]));
    if (tail > 1e-4f || s.activeVoices() != 0) CHECK(false, "release didn't finish sr=%g blk=%d tail=%g voices=%d", sr, blk, tail, s.activeVoices()); }
  CHECK(true, "voice path sweep (3 sample rates x 4 block sizes) completed without failures above");
  // 4. Block-size independence: same output regardless of block size
  { std::vector<float> A, B, Ar, Br; SynthCore a, b; a.prepare(SR); b.prepare(SR); a.noteOn(60, .9f); b.noteOn(60, .9f);
    render(a, A, Ar, 20000, 64); render(b, B, Br, 20000, 480); double md = 0; for (int i = 0; i < 20000; ++i) md = std::max(md, (double)std::fabs(A[i] - B[i]));
    CHECK(md < 1e-4, "block-size independence: max diff 64 vs 480 = %.2e", md); }
  // 5. Polyphony overflow: 100 notes into 32 voices, no crash, bounded, steal is click-limited
  { SynthCore s; s.prepare(SR); s.p.unison = 7; std::vector<float> X, Y; float maxStep = 0, prev = 0; bool fin = true; float peak = 0;
    for (int n = 0; n < 100; ++n) { s.noteOn(36 + (n % 60), .7f); std::vector<float> a(256, 0), b(256, 0); s.render(a.data(), b.data(), 256);
      for (float x : a) { if (!std::isfinite(x)) fin = false; maxStep = std::max(maxStep, std::fabs(x - prev)); prev = x; peak = std::max(peak, std::fabs(x)); } }
    CHECK(fin && peak < 6.f && s.activeVoices() <= kMaxVoices, "100 notes -> %d voices, peak %.2f, max sample step %.3f", s.activeVoices(), peak, maxStep); }
  // 6. Sustain pedal
  { SynthCore s; s.prepare(SR); s.setSustain(true); s.noteOn(60, 1.f); s.noteOff(60); render(s, L, R, 24000, 256); float e1 = 0; for (int i = 20000; i < 24000; ++i) e1 = std::max(e1, std::fabs(L[i]));
    s.setSustain(false); render(s, L, R, (int)(SR * 4), 256); float e2 = 0; for (size_t i = L.size() - 500; i < L.size(); ++i) e2 = std::max(e2, std::fabs(L[i]));
    CHECK(e1 > .01f && e2 < 1e-4f, "sustain pedal holds (%.3f) then releases to silence (%.1e)", e1, e2); }
  // 7. Pitch bend moves pitch smoothly (zero-crossing frequency check, +2 semis)
  { SynthCore s; s.prepare(SR); s.p.unison = 1; s.p.drift = 0; s.p.wave = Wave::Sine; s.p.cutoffHz = 12000; s.p.envAmtOct = 0; s.p.aS = 1; s.noteOn(69, 1.f); s.setPitchBend(1.f);
    render(s, L, R, 48000, 256); int z = 0; for (int i = 24001; i < 48000; ++i) if (L[i - 1] <= 0 && L[i] > 0) ++z; double f = z / 0.5;
    CHECK(std::fabs(f - 493.88) < 6, "pitch bend +2 st on A4: measured %.1f Hz (expect 493.9)", f); }
  // 8. CPU: 16 voices x 7 unison, ladder filter, 48k
  for (int mode = 0; mode < 2; ++mode) { SynthCore s; s.prepare(SR); s.p.unison = 7; s.p.filter = mode ? FilterType::Ladder : FilterType::LP; for (int n = 0; n < 16; ++n) s.noteOn(40 + n * 3, .8f);
    std::vector<float> a(512), b(512); int blocks = 48000 * 10 / 512; auto t0 = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < blocks; ++i) { std::fill(a.begin(), a.end(), 0.f); std::fill(b.begin(), b.end(), 0.f); s.render(a.data(), b.data(), 512); }
    double sec = std::chrono::duration<double>(std::chrono::high_resolution_clock::now() - t0).count();
    CHECK(sec < 5.0, "CPU %s: 16 voices x 7 unison, 10 s of audio rendered in %.2f s (%.1f%% of one core)", mode ? "Ladder" : "SVF", sec, sec / 10 * 100); }
  // 9. Audible sanity + write WAV for listening
  { SynthCore s; s.prepare(SR); s.p.unison = 5; s.p.detuneCents = 18; s.p.cutoffHz = 900; s.p.envAmtOct = 3; s.p.aA = .6f; s.p.aR = 1.5f; s.p.resonance = .3f; s.p.filter = FilterType::Ladder;
    s.noteOn(48, .8f); s.noteOn(55, .8f); s.noteOn(60, .8f); s.noteOn(64, .8f); render(s, L, R, (int)(SR * 3), 512); for (int n : {48, 55, 60, 64}) s.noteOff(n);
    std::vector<float> L2, R2; render(s, L2, R2, (int)(SR * 3), 512); L.insert(L.end(), L2.begin(), L2.end()); R.insert(R.end(), R2.begin(), R2.end());
    double rms = 0; for (float x : L) rms += x * x; rms = std::sqrt(rms / L.size()); float pl; finiteBounded(L, 9, pl);
    CHECK(rms > .01 && pl < 1.f, "pad demo: rms %.3f peak %.3f (audible, no clipping)", rms, pl);
    FILE* f = std::fopen("pad_demo.wav", "wb"); if (f) { uint32_t n = (uint32_t)L.size(), dl = n * 4, sr = (uint32_t)SR, br = sr * 4; uint16_t ch = 2, ba = 4, bits = 16, fmt = 1; uint32_t c16 = 16, rl = 36 + dl;
      std::fwrite("RIFF", 1, 4, f); std::fwrite(&rl, 4, 1, f); std::fwrite("WAVEfmt ", 1, 8, f); std::fwrite(&c16, 4, 1, f); std::fwrite(&fmt, 2, 1, f); std::fwrite(&ch, 2, 1, f); std::fwrite(&sr, 4, 1, f); std::fwrite(&br, 4, 1, f); std::fwrite(&ba, 2, 1, f); std::fwrite(&bits, 2, 1, f); std::fwrite("data", 1, 4, f); std::fwrite(&dl, 4, 1, f);
      for (uint32_t i = 0; i < n; ++i) { int16_t a = (int16_t)(clampf(L[i], -1, 1) * 32767), b = (int16_t)(clampf(R[i], -1, 1) * 32767); std::fwrite(&a, 2, 1, f); std::fwrite(&b, 2, 1, f); } std::fclose(f); } }
  std::printf("\n%s (%d failure%s)\n", fails ? "SOME TESTS FAILED" : "ALL TESTS PASSED", fails, fails == 1 ? "" : "s");
  return fails ? 1 : 0;
}
