// Warm Soul Lead verification + demo render. Build: g++ -O2 -std=c++17 tests/lead_tests.cpp -o lead_tests ; run: ./lead_tests [outdir]
#include "../Source/dsp/SynthCore.h"
#include "../Source/dsp/Fx.h"
#include <vector>
#include <cstdio>
#include <string>
using namespace trance;
static int fails = 0;
#define CHECK(c, ...) do { bool ok_ = (c); std::printf("[%s] ", ok_ ? "PASS" : "FAIL"); std::printf(__VA_ARGS__); std::printf("\n"); if (!ok_) ++fails; } while (0)
static const double SR = 48000;
struct Ev { double t; bool on; int n; float v; };
static void run(SynthCore& s, std::vector<Ev> ev, double secs, std::vector<float>& L, std::vector<float>& R, int blk = 256, std::vector<std::pair<double, float>> at = {}) {
  int N = (int)(secs * SR); L.assign(N, 0.f); R.assign(N, 0.f); std::sort(ev.begin(), ev.end(), [](const Ev& a, const Ev& b) { return a.t < b.t; });
  size_t e = 0, a = 0; int i = 0;
  while (i < N) { int next = std::min(N, i + blk);
    for (; e < ev.size() && (int)(ev[e].t * SR) <= i; ++e) { if (ev[e].on) s.noteOn(ev[e].n, ev[e].v); else s.noteOff(ev[e].n); }
    for (; a < at.size() && (int)(at[a].first * SR) <= i; ++a) s.setAftertouch(at[a].second);
    if (e < ev.size()) next = std::min(next, std::max(i + 1, (int)(ev[e].t * SR))); if (a < at.size()) next = std::min(next, std::max(i + 1, (int)(at[a].first * SR)));
    s.render(L.data() + i, R.data() + i, next - i); i = next; }
}
// frequency of a (near-)sinusoid over [t0,t1) by interpolated positive-going zero crossings
static double freqAt(const std::vector<float>& x, double t0, double t1) {
  int a = (int)(t0 * SR), b = (int)(t1 * SR); double first = -1, last = -1; int cnt = 0;
  for (int i = std::max(a, 1); i < b; ++i) if (x[i - 1] < 0 && x[i] >= 0) { double pos = i - 1 + (-x[i - 1]) / (x[i] - x[i - 1]); if (first < 0) first = pos; last = pos; ++cnt; }
  return cnt < 3 ? 0 : (cnt - 1) * SR / (last - first); }
static double db20(double v) { return 20 * std::log10(v + 1e-12); }
static double cents(double f, double ref) { return 1200 * std::log2(f / ref); }
static double rms(const std::vector<float>& x, int a, int b) { double s = 0; for (int i = a; i < b; ++i) s += (double)x[i] * x[i]; return std::sqrt(s / std::max(1, b - a)); }
static void writeWav(const std::string& p, const std::vector<float>& L, const std::vector<float>& R, float gain) {
  FILE* f = fopen(p.c_str(), "wb"); if (!f) return; uint32_t n = (uint32_t)L.size(), dl = n * 4, sr = (uint32_t)SR, br = sr * 4; uint16_t ch = 2, bits = 16, ba = 4, fmt = 1; uint32_t sz = 36 + dl, fs = 16;
  fwrite("RIFF", 1, 4, f); fwrite(&sz, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fs, 4, 1, f); fwrite(&fmt, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&dl, 4, 1, f);
  for (uint32_t i = 0; i < n; ++i) { int16_t a = (int16_t)std::lrintf(clampf(L[i] * gain, -1.f, 1.f) * 32767.f), b = (int16_t)std::lrintf(clampf(R[i] * gain, -1.f, 1.f) * 32767.f); fwrite(&a, 2, 1, f); fwrite(&b, 2, 1, f); } fclose(f); }
static void warmSoulLead(Params& p) {           // design targets from the supplied brief, mapped to engine units
  p.wave = Wave::Saw; p.wave2 = Wave::Triangle; p.osc2Level = .7f; p.osc2Cents = 6.f; p.unison = 2; p.detuneCents = 5.f; p.stereoSpread = .35f; p.drift = .25f;
  p.filter = FilterType::LP; p.cutoffHz = 2600.f; p.resonance = .22f; p.drive = 1.f; p.envAmtOct = .35f; p.keyTrack = .4f; p.fA = .02f; p.fD = .5f; p.fS = .4f; p.fR = .6f;
  p.aA = .035f; p.aD = .65f; p.aS = .82f; p.aR = .85f; p.subLevel = .05f; p.subWave = Wave::Sine; p.master = .35f;
  p.vibRateHz = 4.8f; p.vibCents = 9.f; p.vibDelaySec = .45f; p.vibFadeSec = .4f; p.atVibCents = 10.f; p.atCutOct = .5f; p.mono = true; p.legato = true; p.glideSec = .06f; }

int main(int argc, char** argv) {
  std::string out = argc > 1 ? argv[1] : "."; std::vector<float> L, R;
  // 1. delayed vibrato: none before the delay, full depth after
  { SynthCore s; s.prepare(SR); auto& p = s.p; p.wave = Wave::Sine; p.unison = 1; p.drift = 0; p.cutoffHz = 12000; p.envAmtOct = 0; p.keyTrack = 0; p.aA = .005f; p.aS = 1; p.vibRateHz = 5; p.vibCents = 20; p.vibDelaySec = .5f; p.vibFadeSec = .2f; p.master = .5f;
    run(s, {{0, true, 69, 1.f}}, 3.0, L, R); double ref = 440.0, early = 0, late = 0;
    for (double t = .05; t < .45; t += .02) early = std::max(early, std::fabs(cents(freqAt(L, t, t + .06), ref)));
    for (double t = 1.5; t < 2.8; t += .02) late = std::max(late, std::fabs(cents(freqAt(L, t, t + .06), ref)));
    CHECK(early < 2.0, "vibrato silent before its delay: max deviation %.2f cents in 0.05-0.5 s", early);
    CHECK(late > 12 && late < 24, "vibrato at full depth after delay+fade: peak deviation %.1f cents (set 20; 60 ms window smooths the peaks)", late); }
  // 2. aftertouch adds vibrato (depth 0 -> 20 cents at pressure 1)
  { SynthCore s; s.prepare(SR); auto& p = s.p; p.wave = Wave::Sine; p.unison = 1; p.drift = 0; p.cutoffHz = 12000; p.envAmtOct = 0; p.keyTrack = 0; p.aA = .005f; p.aS = 1; p.vibRateHz = 5; p.vibCents = 0; p.atVibCents = 20; p.vibFadeSec = .01f; p.master = .5f;
    run(s, {{0, true, 69, 1.f}}, 3.0, L, R, 256, {{1.0, 1.f}}); double e = 0, l = 0;
    for (double t = .1; t < .9; t += .02) e = std::max(e, std::fabs(cents(freqAt(L, t, t + .06), 440.0)));
    for (double t = 1.6; t < 2.9; t += .02) l = std::max(l, std::fabs(cents(freqAt(L, t, t + .06), 440.0)));
    CHECK(e < 2 && l > 12, "aftertouch -> vibrato: %.2f cents before pressure, %.1f cents after", e, l); }
  // 3. mono legato + glide: pitch path, no envelope retrigger, fall-back to held note
  { SynthCore s; s.prepare(SR); auto& p = s.p; p.wave = Wave::Sine; p.unison = 1; p.drift = 0; p.cutoffHz = 12000; p.envAmtOct = 0; p.keyTrack = 0; p.aA = .01f; p.aD = .01f; p.aS = .8f; p.mono = true; p.legato = true; p.glideSec = .3f; p.master = .5f;
    double f60 = midiToHz(60), f67 = midiToHz(67);
    run(s, {{0, true, 60, .8f}, {1.0, true, 67, .8f}, {2.0, true, 64, .8f}, {2.5, false, 64, 0}, {3.5, false, 67, 0}, {3.52, false, 60, 0}}, 5.0, L, R);
    double a0 = rms(L, (int)(.6 * SR), (int)(.9 * SR)), aT = rms(L, (int)(1.0 * SR), (int)(1.04 * SR)), aT2 = rms(L, (int)(1.3 * SR), (int)(1.6 * SR));
    CHECK(std::fabs(cents(freqAt(L, .5, .9), f60)) < 3 && std::fabs(cents(freqAt(L, 1.6, 1.95), f67)) < 3, "mono legato holds 60 then glides to 67: %.1f / %.1f cents error after settling", cents(freqAt(L, .5, .9), f60), cents(freqAt(L, 1.6, 1.95), f67));
    double mid = freqAt(L, 1.0, 1.07); CHECK(mid > f60 * 1.005 && mid < f67 * .995, "mid-glide frequency %.1f Hz lies between %.1f and %.1f", mid, f60, f67);
    CHECK(std::fabs(db20(aT / a0)) < 1.0 && std::fabs(db20(aT2 / a0)) < 1.0, "legato: no envelope retrigger (level %.2f dB / %.2f dB vs before)", db20(aT / a0), db20(aT2 / a0));
    double back = freqAt(L, 3.2, 3.45); CHECK(std::fabs(cents(back, f67)) < 5, "release of the newer note (64) returns to the held note (67): %.1f cents error", cents(back, f67));
    CHECK(rms(L, (int)(4.8 * SR), (int)(5 * SR)) < 1e-3, "silence after the last release"); }
  // 4. determinism across block sizes with every new feature active
  { std::vector<float> A, B, C, D; for (int k = 0; k < 2; ++k) { SynthCore s; s.prepare(SR); warmSoulLead(s.p); run(s, {{0, true, 70, .8f}, {.5, true, 74, .8f}, {.55, false, 70, 0}, {2, false, 74, 0}}, 4, k ? A : C, k ? B : D, k ? 480 : 64, {{1.0, .6f}}); }
    double md = 0; for (size_t i = 0; i < A.size(); ++i) md = std::max(md, (double)std::fabs(A[i] - C[i])); CHECK(md < 1e-6, "block-size independence (64 vs 480) with vibrato/glide/aftertouch active: max diff %.2e", md); }
  // 5. demo phrase: dry vs processed, loudness-matched
  { SynthCore s; s.prepare(SR); warmSoulLead(s.p); std::vector<Ev> ev; auto note = [&](double t, double d, int n, float v) { ev.push_back({t, true, n, v}); ev.push_back({t + d, false, n, 0}); };
    note(0.0, 1.0, 70, .7f); note(0.9, .8, 74, .75f); note(1.6, .45, 72, .65f); note(2.0, 1.6, 75, .8f); note(4.0, .5, 77, .7f); note(4.45, 2.2, 79, .85f); note(7.2, .75, 75, .7f); note(7.9, .65, 72, .65f); note(8.5, 2.6, 70, .75f);
    run(s, ev, 15.0, L, R, 256, {{9.0, .0f}, {9.6, .7f}, {10.4, .0f}}); SynthCore::finalize(L.data(), R.data(), (int)L.size());
    std::vector<float> wL = L, wR = R; FxChain c; c.prepare(SR);
    c.sat.mode = Saturator::Tube; c.sat.driveDb = 5; c.sat.mix = .6f; c.chorus.mix = .28f; c.chorus.depthMs = 2.4f; c.chorus.rateHz = .7f; c.chorus.voices = 3;
    c.delay.timeMs = 375; c.delay.feedback = .32f; c.delay.toneHz = 2800; c.delay.mix = .2f; c.delay.wow = .25f; c.reverb.rt60 = 1.9f; c.reverb.hfDamp = .55f; c.reverb.mix = .22f; c.reverb.preMs = 22; c.imager.width = 1.15f;
    for (int i = 0; i < (int)wL.size(); i += 256) c.process(wL.data() + i, wR.data() + i, std::min(256, (int)wL.size() - i));
    int lat = c.latency(); std::vector<float> dL(L.size(), 0.f), dR(L.size(), 0.f); for (size_t i = lat; i < L.size(); ++i) { dL[i] = L[i - lat]; dR[i] = R[i - lat]; }
    int a = (int)(.2 * SR), b = (int)(11 * SR); double rd = std::sqrt(.5 * (std::pow(rms(dL, a, b), 2) + std::pow(rms(dR, a, b), 2))), rw = std::sqrt(.5 * (std::pow(rms(wL, a, b), 2) + std::pow(rms(wR, a, b), 2)));
    float match = (float)(rd / rw); for (size_t i = 0; i < wL.size(); ++i) { wL[i] *= match; wR[i] *= match; }
    float pkd = 0, pkw = 0; for (size_t i = 0; i < L.size(); ++i) { pkd = std::max(pkd, std::max(std::fabs(dL[i]), std::fabs(dR[i]))); pkw = std::max(pkw, std::max(std::fabs(wL[i]), std::fabs(wR[i]))); }
    float g = .8f / std::max(pkd, pkw); double dc = 0; for (float x : wL) dc += x; dc /= wL.size(); double num = 0, d1 = 0, d2 = 0; for (size_t i = a; i < (size_t)b; ++i) { num += wL[i] * wR[i]; d1 += wL[i] * wL[i]; d2 += wR[i] * wR[i]; }
    std::printf("demo: latency %d smp, loudness-match gain on processed %.2f dB, peaks dry %.2f wet %.2f (before common gain %.2f dB), wet DC %.5f, wet L/R corr %.3f\n", lat, db20(match), pkd, pkw, db20(g), dc, num / std::sqrt(d1 * d2));
    CHECK(std::isfinite(pkw) && g > .1f && std::fabs(dc) < .002, "demo render finite, DC-free, headroom ok");
    writeWav(out + "/warm_soul_lead_demo_dry.wav", dL, dR, g); writeWav(out + "/warm_soul_lead_demo_processed.wav", wL, wR, g); }
  std::printf("\n%s (%d failures)\n", fails ? "SOME TESTS FAILED" : "ALL LEAD TESTS PASSED", fails); return fails ? 1 : 0;
}
