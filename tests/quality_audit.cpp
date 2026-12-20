// Category quality gate. Objective metrics only: they catch defects, they do NOT replace listening.
// Build: g++ -O2 -std=c++17 tests/quality_audit.cpp -o quality_audit
#include "../Source/dsp/SynthCore.h"
#include <vector>
#include <complex>
#include <cstdio>
#include <string>
using namespace trance;
enum Cat { Pad, Lead, Bass, Pluck };
struct Patch { const char* name; Cat cat; Params p; };
static const double SR = 48000;
static void fft(std::vector<std::complex<double>>& a) {
  size_t n = a.size();
  for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
  for (size_t len = 2; len <= n; len <<= 1) { double ang = -2 * kPi / len; std::complex<double> wl(std::cos(ang), std::sin(ang));
    for (size_t i = 0; i < n; i += len) { std::complex<double> w(1); for (size_t j = 0; j < len / 2; ++j) { auto u = a[i + j], v = a[i + j + len / 2] * w; a[i + j] = u + v; a[i + j + len / 2] = u - v; w *= wl; } } } }
struct Spec { double centroid, lowFrac, inharmDb, highDb; };
static Spec spectrum(const float* x, int N, double f0) {
  std::vector<std::complex<double>> a(N); for (int i = 0; i < N; ++i) a[i] = x[i] * (.5 - .5 * std::cos(2 * kPi * i / N)); fft(a);
  double tot = 0, cw = 0, low = 0, bad = 0, high = 0, bh = SR / N;
  for (int k = 4; k < N / 2; ++k) { double pw = std::norm(a[k]), f = k * bh; tot += pw; cw += pw * f; if (f < 250) low += pw; if (f > 1500) high += pw; double h = std::round(f / f0); if (std::fabs(f - h * f0) / bh > 4.0) bad += pw; }
  return { cw / tot, low / tot, 10 * std::log10(bad / tot + 1e-30), 10 * std::log10(high / tot + 1e-30) }; }
struct Render { std::vector<float> L, R; };
static Render play(const Patch& pt, int note, float vel, double sec, bool release = false) {
  SynthCore s; s.prepare(SR); s.p = pt.p; s.noteOn(note, vel); int tot = (int)(SR * sec); Render r; r.L.assign(tot, 0); r.R.assign(tot, 0);
  for (int i = 0; i < tot; i += 256) { int n = std::min(256, tot - i); s.render(&r.L[i], &r.R[i], n); SynthCore::finalize(&r.L[i], &r.R[i], n); if (release && i == 0) {} }
  return r; }
static double rmsDb(const float* x, int n) { double a = 0; for (int i = 0; i < n; ++i) a += x[i] * x[i]; return 10 * std::log10(a / n + 1e-20); }
static double corr(const std::vector<float>& L, const std::vector<float>& R, int a, int b) {
  double sl = 0, sr_ = 0, sll = 0, srr = 0, slr = 0; int n = b - a; for (int i = a; i < b; ++i) { sl += L[i]; sr_ += R[i]; sll += L[i] * L[i]; srr += R[i] * R[i]; slr += L[i] * R[i]; }
  double cl = sll - sl * sl / n, cr = srr - sr_ * sr_ / n, c = slr - sl * sr_ / n; return c / (std::sqrt(cl * cr) + 1e-20); }

static int fails = 0;
static void chk(bool ok, const char* patch, const char* what, double v) { if (!ok) { ++fails; std::printf("   FAIL %-22s %-44s = %.3f\n", patch, what, v); } }

static std::vector<Patch> patches() {
  std::vector<Patch> v; Params p;
  p = Params(); p.wave = Wave::Saw; p.unison = 7; p.detuneCents = 14; p.stereoSpread = .9f; p.drift = .3f; p.filter = FilterType::LP; p.cutoffHz = 700; p.resonance = .2f; p.envAmtOct = 1.5f;
  p.aA = .9f; p.aD = 1.f; p.aS = .85f; p.aR = 2.f; p.fA = 1.5f; p.fD = 2.f; p.fS = .6f; p.lfoRate = .15f; p.lfoCutOct = .8f; p.subLevel = .0f; p.master = .35f; v.push_back({ "Pad: Slow Saw Cloud", Pad, p });
  p = Params(); p.wave = Wave::Saw; p.unison = 5; p.detuneCents = 9; p.stereoSpread = .6f; p.filter = FilterType::Ladder; p.cutoffHz = 1800; p.resonance = .3f; p.drive = 1.3f; p.envAmtOct = 2.f; p.aA = .005f; p.aD = .2f; p.aS = .8f; p.aR = .35f; p.fD = .35f; p.fS = .5f; p.master = .4f; p.noiseLevel = 0; v.push_back({ "Lead: Supersaw", Lead, p });
  p = Params(); p.wave = Wave::Saw; p.unison = 1; p.drift = .05f; p.filter = FilterType::Ladder; p.cutoffHz = 350; p.resonance = .15f; p.drive = 1.2f; p.envAmtOct = 2.f; p.keyTrack = .2f; p.aA = .003f; p.aD = .25f; p.aS = .8f; p.aR = .15f; p.fD = .25f; p.fS = .2f; p.subLevel = .8f; p.master = .5f; v.push_back({ "Bass: Sub Saw", Bass, p });
  p = Params(); p.wave = Wave::Square; p.pulseWidth = .35f; p.unison = 3; p.detuneCents = 8; p.stereoSpread = .5f; p.filter = FilterType::LP; p.cutoffHz = 700; p.resonance = .25f; p.envAmtOct = 3.5f; p.keyTrack = .6f; p.aA = .001f; p.aD = .35f; p.aS = 0; p.aR = .2f; p.fD = .25f; p.fS = 0; p.master = .5f; v.push_back({ "Pluck: PWM Pluck", Pluck, p });
  return v; }

int main() {
  int total = 0; for (auto& pt : patches()) {
    std::printf("%s\n", pt.name); const int base = (pt.cat == Bass) ? 36 : (pt.cat == Pad ? 48 : 60);
    double lev[4]; int oi = 0;
    for (int oct = 0; oct < 4; ++oct) { int note = base + 12 * (oct - 1 + (pt.cat == Bass ? 1 : 0)); if (note < 24) note = 24; if (note > 96) note = 96; double f0 = midiToHz((float)note);
      for (float vel : { .35f, .7f, 1.f }) {
        ++total; Render r = play(pt, note, vel, pt.cat == Pluck ? 2.5 : 5.0); int n = (int)r.L.size(); char tag[64]; std::snprintf(tag, 64, "note %d vel %.2f", note, vel);
        double pk = 0, dc = 0; bool fin = true; for (int i = 0; i < n; ++i) { for (float x : { r.L[i], r.R[i] }) { if (!std::isfinite(x)) fin = false; pk = std::max(pk, (double)std::fabs(x)); } }
        for (int i = n / 2; i < n; ++i) dc += r.L[i]; dc /= (n / 2.0);
        chk(fin, pt.name, tag, fin); chk(pk <= 1.0, pt.name, "peak <= 1.0 (post limiter)", pk); chk(std::fabs(dc) < .003, pt.name, "DC offset", dc);
        double clickMax = 0; for (int i = 4; i < n - 1; ++i) { double d2 = std::fabs(r.L[i + 1] - 2 * r.L[i] + r.L[i - 1]); if (i > 2000) clickMax = std::max(clickMax, d2); }
        const int W = 16384, st = pt.cat == Pluck ? 4800 : 3 * 48000;
        double db = rmsDb(&r.L[st], 8192); chk(db > -45 && db < -8, pt.name, "RMS level window (-45..-8 dBFS)", db);
        if (vel == 1.f) lev[oi++] = db; 
        Spec sp = spectrum(&r.L[st], W, f0);
        if (pt.cat == Bass && note <= 48) { chk(sp.lowFrac > .5, pt.name, "bass: >50% energy below 250 Hz", sp.lowFrac); chk(corr(r.L, r.R, st, st + 8192) > .95, pt.name, "bass: mono-compatible (L/R corr)", corr(r.L, r.R, st, st + 8192)); }
        if (pt.cat == Lead && note <= 72) { chk(sp.highDb > -30 && sp.highDb < -3, pt.name, "lead: presence (energy >1.5k, -30..-3 dB)", sp.highDb); }
        if (pt.cat == Pad) { double c = corr(r.L, r.R, st, st + 16384); chk(c < .97 && c > .2, pt.name, "pad: stereo width stable & real (corr .2..97)", c); }
        if (pt.cat == Pluck && vel == 1.f) { int pkI = 0; double m = 0; for (int i = 0; i < n; ++i) if (std::fabs(r.L[i]) > m) { m = std::fabs(r.L[i]); pkI = i; }
          double lateDb = rmsDb(&r.L[48000], 4800) - rmsDb(&r.L[0], 4800); chk(pkI < 0.03 * SR, pt.name, "pluck: peak within 30 ms", pkI / SR * 1000); chk(lateDb < -12, pt.name, "pluck: decays >12 dB by 1 s", lateDb); }
        if (pt.cat != Bass && pt.cat != Pluck && vel == 1.f && f0 < 2500) { Patch q = pt; q.p.unison = 1; q.p.drift = 0; q.p.lfoCutOct = 0; Render rq = play(q, note, 1.f, 5.0); Spec sq = spectrum(&rq.L[st], W, f0); chk(sq.inharmDb < -22, pt.name, "aliasing: single-osc inharmonic energy (< -22 dB)", sq.inharmDb); }
      } }
    // velocity response (note base): louder with velocity
    { int w0 = pt.cat == Pluck ? 4800 : 3 * 48000; double a = rmsDb(&play(pt, base, .3f, 5).L[w0], 8192), b = rmsDb(&play(pt, base, 1.f, 5).L[w0], 8192); chk(b - a > 3 && b - a < 20, pt.name, "velocity .3->1.0 level change (3..20 dB)", b - a); }
    // octave consistency at vel 1 (loudness across 4 octaves)
    { double mn = 0, mx = -99; mn = 99; for (double d : lev) { mn = std::min(mn, d); mx = std::max(mx, d); } chk(mx - mn < 9, pt.name, "level spread across 4 octaves (< 9 dB)", mx - mn); std::printf("   octave levels dB: %.1f %.1f %.1f %.1f\n", lev[0], lev[1], lev[2], lev[3]); }
    // pad movement: spectral centroid must evolve; static pad fails
    if (pt.cat == Pad) { Render r = play(pt, base, .8f, 12.0); double cmin = 1e9, cmax = 0, cm = 0; int c = 0; for (int s0 = 48000; s0 + 16384 < (int)r.L.size(); s0 += 24000) { double ce = spectrum(&r.L[s0], 16384, midiToHz((float)base)).centroid; cmin = std::min(cmin, ce); cmax = std::max(cmax, ce); cm += ce; ++c; }
      double rel = (cmax - cmin) / (cm / c); chk(rel > .08, pt.name, "pad: spectral movement over 12 s (rel. centroid range > 8%)", rel); }
  }
  std::printf("\n%d sound/note/velocity renders audited, %d check failures\n", total, fails); return fails ? 1 : 0; }
