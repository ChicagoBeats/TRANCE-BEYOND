// Offline verification of Source/dsp/Fx.h. Build: g++ -O2 -std=c++17 tests/fx_tests.cpp -o fx_tests
#include "../Source/dsp/Fx.h"
#include <vector>
#include <complex>
#include <cstdio>
#include <chrono>
using namespace trance;
static int fails = 0;
#define CHECK(c, ...) do { bool ok_ = (c); std::printf("[%s] ", ok_ ? "PASS" : "FAIL"); std::printf(__VA_ARGS__); std::printf("\n"); if (!ok_) ++fails; } while (0)
static const double SR = 48000;
static void fft(std::vector<std::complex<double>>& a) { size_t n = a.size();
  for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
  for (size_t len = 2; len <= n; len <<= 1) { double ang = -2 * kPi / len; std::complex<double> wl(std::cos(ang), std::sin(ang));
    for (size_t i = 0; i < n; i += len) { std::complex<double> w(1); for (size_t j = 0; j < len / 2; ++j) { auto u = a[i + j], v = a[i + j + len / 2] * w; a[i + j] = u + v; a[i + j + len / 2] = u - v; w *= wl; } } } }
static double inharmonicDb(const float* x, int N, double f0) {      // power not within +-3 bins of a harmonic of f0
  std::vector<std::complex<double>> a(N); for (int i = 0; i < N; ++i) a[i] = x[i] * (0.5 - 0.5 * std::cos(2 * kPi * i / N));
  fft(a); double tot = 0, bad = 0, bin = SR / N; for (int k = 4; k < N / 2; ++k) { double p = std::norm(a[k]), f = k * bin, h = std::round(f / f0), d = std::fabs(f - h * f0) / bin; tot += p; if (d > 3.0) bad += p; }
  return 10 * std::log10(bad / tot + 1e-30); }
static double rms(const float* x, int n) { double s = 0; for (int i = 0; i < n; ++i) s += (double)x[i] * x[i]; return std::sqrt(s / std::max(1, n)); }
static double db(double v) { return 20 * std::log10(v + 1e-12); }
static bool fin(const std::vector<float>& v, float& pk) { pk = 0; for (float x : v) { if (!std::isfinite(x)) return false; pk = std::max(pk, std::fabs(x)); } return true; }

int main() {
  float pk; Rng rn;
  // 1. oversampler: latency and passband gain
  { Oversampler2x o; int pos = 0; float best = 0; for (int i = 0; i < 64; ++i) { float y = o.process(i == 0 ? 1.f : 0.f, [](float v) { return v; }); if (std::fabs(y) > best) { best = std::fabs(y); pos = i; } }
    CHECK(pos == Oversampler2x::LAT && best > .45f, "oversampler impulse peak at sample %d (expect %d), amplitude %.3f", pos, Oversampler2x::LAT, best);
    Oversampler2x o2; std::vector<float> y(8192); for (int i = 0; i < 8192; ++i) y[i] = o2.process(.5f * std::sin(2 * kPi * 1000 * i / SR), [](float v) { return v; });
    double g = rms(&y[2000], 6000) / (.5 / std::sqrt(2.0)); CHECK(std::fabs(db(g)) < .3, "oversampler 1 kHz passband gain %.2f dB", db(g)); }
  // 2. saturator: unity small-signal gain, aliasing improvement from oversampling, DC after tube bias
  for (int m = 0; m < 2; ++m) { Saturator s; s.prepare(SR); s.mode = m ? Saturator::Tape : Saturator::Tube; s.driveDb = 18; s.mix = 1; s.toneHz = 20000; int N = 16384; std::vector<float> L(N), R(N);
    for (int i = 0; i < N; ++i) L[i] = R[i] = .005f * std::sin(2 * kPi * 1000 * i / SR);
    s.process(L.data(), R.data(), N); double g = rms(&L[4000], 8000) / (.005 / std::sqrt(2.0));
    CHECK(std::fabs(db(g)) < (m ? 1.3 : .6), "saturator %s small-signal gain %.2f dB (drive 18 dB)", m ? "tape" : "tube", db(g)); }
  { double f0 = 3100; int N = 32768; double r[2];
    for (int o = 0; o < 2; ++o) { Saturator s; s.prepare(SR); s.mode = Saturator::Tube; s.oversample = o; s.driveDb = 24; s.mix = 1; s.toneHz = 20000; std::vector<float> L(N), R; for (int i = 0; i < N; ++i) L[i] = .5f * std::sin(2 * kPi * f0 * i / SR); R = L; s.process(L.data(), R.data(), N); r[o] = inharmonicDb(&L[2048], N - 2048 - 2048 + 2048 > N ? N - 4096 : 16384, f0); }
    CHECK(r[1] < r[0] - 8, "tube drive 24 dB @3.1 kHz inharmonic (alias) energy: oversampled %.1f dB vs plain %.1f dB (need >= 8 dB better)", r[1], r[0]);
    Saturator s; s.prepare(SR); s.mode = Saturator::Tube; s.driveDb = 18; std::vector<float> L(48000), R; for (int i = 0; i < 48000; ++i) L[i] = .3f * std::sin(2 * kPi * 220 * i / SR); R = L; s.process(L.data(), R.data(), 48000);
    double mean = 0; for (int i = 24000; i < 48000; ++i) mean += L[i]; mean /= 24000; CHECK(std::fabs(mean) < .003, "tube bias leaves DC %.5f after blocker", mean); }
  // 3. chorus: bass mono-compat, boundedness at extremes
  { Chorus c; c.prepare(SR); c.mix = 1; c.voices = 4; int N = 48000; std::vector<float> L(N), R(N); for (int i = 0; i < N; ++i) L[i] = R[i] = .4f * std::sin(2 * kPi * 80 * i / SR); c.process(L.data(), R.data(), N);
    double num = 0, dl = 0, dr = 0; for (int i = 12000; i < N; ++i) { num += L[i] * R[i]; dl += L[i] * L[i]; dr += R[i] * R[i]; } double corr = num / std::sqrt(dl * dr + 1e-20);
    CHECK(corr > .97, "chorus 80 Hz tone stays mono-compatible: L/R correlation %.4f", corr);
    Chorus e; e.prepare(SR); e.depthMs = 99; e.rateHz = 99; e.delayMs = 0; e.voices = 99; e.mix = 5; std::vector<float> a(N), b(N); for (int i = 0; i < N; ++i) a[i] = b[i] = rn.bi(); e.process(a.data(), b.data(), N);
    CHECK(fin(a, pk) && pk < 3.f, "chorus extreme params finite, peak %.2f on full-scale noise", pk); }
  // 4. tape delay: echo timing, stability at max feedback, decay
  { TapeDelay d; d.prepare(SR); d.timeMs = 250; d.feedback = .5f; d.mix = 1; d.wow = 0; d.satDb = 0; d.toneHz = 16000; int N = (int)(SR * 12); std::vector<float> L(N, 0.f), R(N, 0.f); L[0] = R[0] = 1.f; d.process(L.data(), R.data(), N);
    int pos = 0; float best = 0; for (int i = 100; i < (int)(SR * .4); ++i) if (std::fabs(L[i]) > best) { best = std::fabs(L[i]); pos = i; }
    CHECK(std::fabs(pos / SR * 1000 - 250) < 3, "tape delay first echo at %.1f ms (set 250)", pos / SR * 1000);
    CHECK(db(rms(&L[(int)(SR * 10)], (int)(SR * 2))) < -60, "tape delay fb 0.5 tail at 10 s is %.1f dB (< -60)", db(rms(&L[(int)(SR * 10)], (int)(SR * 2))));
    TapeDelay e; e.prepare(SR); e.feedback = 9; e.satDb = 24; e.timeMs = 20; e.wow = 1; e.mix = 1; std::vector<float> a(N), b(N); for (int i = 0; i < N; ++i) a[i] = b[i] = (i < 48000) ? rn.bi() : 0.f; e.process(a.data(), b.data(), N);
    CHECK(fin(a, pk) && pk < 4.f, "tape delay feedback request 9.0 (clamped to 0.92) stays bounded, peak %.2f", pk); }
  // 5. reverb: measured RT60 vs set value (Schroeder backward integration, T20 extrapolated), finite/bounded
  for (float T : {1.0f, 2.5f, 5.0f}) { Reverb rv; rv.prepare(SR); rv.rt60 = T; rv.hfDamp = 0; rv.mix = 1; rv.preMs = 0; rv.modDepth = 0; int N = (int)(SR * (T * 1.6f + 1)); std::vector<float> L(N, 0.f), R(N, 0.f); L[0] = R[0] = 1.f; rv.process(L.data(), R.data(), N);
    for (int i = 0; i < 2400; ++i) { L[i] = R[i] = 0; }                                    // drop the direct sound (first 50 ms)
    std::vector<double> edc(N); double acc = 0; for (int i = N - 1; i >= 0; --i) { acc += (double)L[i] * L[i]; edc[i] = acc; } double e0 = edc[2400];
    int i5 = 0, i25 = 0; for (int i = 2400; i < N; ++i) { double d = 10 * std::log10(edc[i] / e0 + 1e-30); if (!i5 && d <= -5) i5 = i; if (!i25 && d <= -25) { i25 = i; break; } }
    double rt = 3.0 * (i25 - i5) / SR; CHECK(i25 > 0 && std::fabs(rt - T) / T < .3, "reverb rt60 set %.1f s -> measured %.2f s (within 30%%)", T, rt); }
  { Reverb rv; rv.prepare(SR); rv.rt60 = 30; rv.size = 2; rv.mix = 1; rv.hfDamp = 1; int N = (int)(SR * 20); std::vector<float> L(N), R(N); for (int i = 0; i < N; ++i) L[i] = R[i] = (i < 96000) ? .5f * rn.bi() : 0.f; rv.process(L.data(), R.data(), N);
    bool f = fin(L, pk); float pr; bool f2 = fin(R, pr); CHECK(f && f2 && pk < 12.f, "reverb rt60=30 s size=2 on 2 s of noise: finite, peak %.2f", std::max(pk, pr)); }
  // 6. imager: bass mono, highs widened
  { Imager im; im.prepare(SR); im.width = 2; int N = 48000; std::vector<float> L(N), R(N); for (int i = 0; i < N; ++i) { float v = .3f * std::sin(2 * kPi * 60 * i / SR); L[i] = v; R[i] = -v; } im.process(L.data(), R.data(), N);
    double sd = 0, in = 0; for (int i = 12000; i < N; ++i) { sd += (L[i] - R[i]) * (L[i] - R[i]); in += .36 * std::sin(2 * kPi * 60 * i / SR) * std::sin(2 * kPi * 60 * i / SR) * 4; }
    CHECK(10 * std::log10(sd / in) < -25, "imager: 60 Hz out-of-phase side energy %.1f dB re input (< -25, 4th-order crossover)", 10 * std::log10(sd / in));
    Imager i2; i2.prepare(SR); i2.width = 2; std::vector<float> a(N), b(N); for (int i = 0; i < N; ++i) { float v = .2f * std::sin(2 * kPi * 3000 * i / SR); a[i] = v; b[i] = -v; } i2.process(a.data(), b.data(), N);
    CHECK(std::fabs(db(rms(&a[12000], 20000) / (.2 / std::sqrt(2.0)) ) - 6.0) < .5, "imager: 3 kHz side widened x2 = %+.2f dB (expect +6)", db(rms(&a[12000], 20000) / (.2 / std::sqrt(2.0)))); }
  // 7. chain: bypass bit-exact, whole chain stress + CPU
  { FxChain c; c.prepare(SR); c.bypass = true; int N = 4800; std::vector<float> L(N), R(N), L0, R0; for (int i = 0; i < N; ++i) L[i] = R[i] = rn.bi(); L0 = L; R0 = R; c.process(L.data(), R.data(), N); CHECK(L == L0 && R == R0, "chain bypass is bit-exact");
    FxChain d; d.prepare(SR); d.sat.driveDb = 36; d.chorus.voices = 6; d.delay.feedback = 1; d.reverb.rt60 = 30; d.reverb.mix = 1; d.imager.width = 2; int M = (int)(SR * 30); std::vector<float> a(M), b(M);
    for (int i = 0; i < M; ++i) a[i] = b[i] = (i < 48000) ? rn.bi() : 0.f; d.process(a.data(), b.data(), M); bool f = fin(a, pk); CHECK(f && pk < 25.f, "full chain, every effect at its limit, noise burst: finite, peak %.2f", pk);
    FxChain e; e.prepare(SR); auto t0 = std::chrono::steady_clock::now(); int K = (int)(SR * 10); std::vector<float> x(K), y(K); for (int i = 0; i < K; ++i) x[i] = y[i] = .3f * std::sin(2 * kPi * 220 * i / SR);
    for (int i = 0; i < K; i += 256) e.process(x.data() + i, y.data() + i, std::min(256, K - i)); double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    CHECK(sec < 3.0, "CPU: full chain (sat+chorus+tape delay+FDN reverb+imager), 10 s stereo rendered in %.2f s (%.1f%% of one core)", sec, sec * 10); }
  std::printf("\n%s (%d failures)\n", fails ? "SOME TESTS FAILED" : "ALL FX TESTS PASSED", fails); return fails ? 1 : 0;
}
