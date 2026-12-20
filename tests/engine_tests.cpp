// Tests for Source/PluginEngine.h (the exact path Plugin.cpp uses). Build: g++ -O2 -std=c++17 tests/engine_tests.cpp -o engine_tests
#include "../Source/PluginEngine.h"
#include <cstdio>
#include <chrono>
#include <set>
#include <string>
using namespace trance;
static int fails = 0;
#define CHECK(c, ...) do { if (c) std::printf("[PASS] "); else { std::printf("[FAIL] "); ++fails; } std::printf(__VA_ARGS__); std::printf("\n"); } while (0)

struct Ev { int at; int type; int note; float vel; };   // type 0 = on, 1 = off, 2 = bend(note as value*1000)
struct Out { std::vector<float> L, R; };

// Mirrors Plugin::processBlock: setParams once per block, split the block at MIDI events, render, then effects.
static Out run(const float* vals, double sr, int block, int total, const std::vector<Ev>& evs) {
  Engine e; e.prepare(sr); Out o; o.L.assign(total, 0.f); o.R.assign(total, 0.f);
  for (int start = 0; start < total; start += block) {
    int n = std::min(block, total - start); e.setParams(vals); int pos = 0;
    for (const auto& ev : evs) if (ev.at >= start && ev.at < start + n) {
      int at = ev.at - start; if (at > pos) { e.render(&o.L[start + pos], &o.R[start + pos], at - pos); pos = at; }
      if (ev.type == 0) e.noteOn(ev.note, ev.vel); else if (ev.type == 1) e.noteOff(ev.note); else e.pitchBend(ev.note / 1000.f); }
    if (pos < n) e.render(&o.L[start + pos], &o.R[start + pos], n - pos);
    e.finish(&o.L[start], &o.R[start], n);
  }
  return o;
}
static bool finiteBounded(const Out& o, float& pk) { pk = 0; for (size_t i = 0; i < o.L.size(); ++i) { float a = o.L[i], b = o.R[i]; if (!std::isfinite(a) || !std::isfinite(b)) return false; pk = std::max(pk, std::max(std::fabs(a), std::fabs(b))); } return pk <= 1.0001f; }
static float rmsOf(const Out& o) { double s = 0; for (size_t i = 0; i < o.L.size(); ++i) s += o.L[i] * o.L[i] + o.R[i] * o.R[i]; return (float)std::sqrt(s / (2.0 * o.L.size())); }
static const std::vector<Ev> chord = { {0,0,48,.8f}, {0,0,52,.8f}, {0,0,55,.8f}, {0,0,60,.8f}, {12000,1,48,0}, {12000,1,52,0}, {12000,1,55,0}, {12000,1,60,0} };

int main() {
  const Spec* S = specs();
  // 1. parameter table
  { std::set<std::string> ids; bool ok = true;
    for (int i = 0; i < kNumParams; ++i) { const Spec& s = S[i]; bool good = s.id && *s.id && s.mn < s.mx && s.def >= s.mn && s.def <= s.mx && ids.insert(s.id).second;
      for (const char* c = s.id; c && *c; ++c) good = good && ((*c >= 'a' && *c <= 'z') || (*c >= '0' && *c <= '9') || *c == '_');
      if (s.centre != 0.f) good = good && s.centre > s.mn && s.centre < s.mx;
      if (s.kind == Kind::Choice) { int cnt = 1; for (const char* c = s.choices; *c; ++c) cnt += (*c == '|'); good = good && cnt == (int)s.mx + 1; }
      if (!good) { std::printf("  bad spec %d (%s)\n", i, s.id ? s.id : "?"); ok = false; } }
    CHECK(ok, "parameter table: %d params, unique ids, defaults/ranges/centres/choice counts valid", (int)kNumParams); }
  // 2. defaults make sound
  { float v[kNumParams]; defaultValues(v); Out o = run(v, 48000, 512, 48000, {{0,0,60,.8f},{30000,1,60,0}}); float pk; bool ok = finiteBounded(o, pk);
    CHECK(ok && rmsOf(o) > .01f, "default patch C4: audible (rms %.3f), finite, peak %.3f <= 1", rmsOf(o), pk); }
  // 3. every parameter at min and at max, chord, 2 sample rates, awkward block sizes
  { int bad = 0, runs = 0; float worst = 0;
    for (double sr : {44100.0, 48000.0}) for (int i = 0; i < kNumParams; ++i) for (int ex = 0; ex < 2; ++ex) {
      float v[kNumParams]; defaultValues(v); v[i] = ex ? S[i].mx : S[i].mn; if (S[i].kind == Kind::Bool && ex) { /* on */ }
      Out o = run(v, sr, 37, 16000, chord); float pk; ++runs; if (!finiteBounded(o, pk)) { ++bad; std::printf("  FAIL param %s=%g sr %.0f\n", S[i].id, v[i], sr); } worst = std::max(worst, pk); }
    CHECK(bad == 0, "each of %d params at min and max (%d renders, chord, block 37): finite, bounded, worst peak %.3f", (int)kNumParams, runs, worst); }
  { for (int ex = 0; ex < 2; ++ex) { float v[kNumParams]; for (int i = 0; i < kNumParams; ++i) v[i] = ex ? S[i].mx : S[i].mn; Out o = run(v, 48000, 256, 24000, chord); float pk;
      CHECK(finiteBounded(o, pk), "ALL params at their %s simultaneously: finite, peak %.3f", ex ? "MAX" : "MIN", pk); } }
  // 4. factory programs
  { for (int k = 0; k < (int)programs().size(); ++k) { float v[kNumParams]; programValues(k, v); bool inRange = true; for (int i = 0; i < kNumParams; ++i) inRange = inRange && v[i] >= S[i].mn && v[i] <= S[i].mx;
      Out o = run(v, 48000, 480, 72000, {{0,0,48,.8f},{0,0,55,.8f},{0,0,64,.8f},{40000,1,48,0},{40000,1,55,0},{40000,1,64,0}}); float pk; bool ok = finiteBounded(o, pk);
      CHECK(inRange && ok && rmsOf(o) > .005f, "program %d '%s': values in range, audible (rms %.3f), peak %.3f", k, programs()[k].name, rmsOf(o), pk); } }
  // 5. constant latency: impulse in, effects chain otherwise off
  { for (int on = 0; on < 2; ++on) { float v[kNumParams]; defaultValues(v); v[satOn] = (float)on; v[satMix] = 1.f; v[satDrive] = 0.f;
      Engine e; e.prepare(48000); e.setParams(v); std::vector<float> L(256, 0.f), R(256, 0.f); L[10] = .5f; R[10] = .5f; e.finish(L.data(), R.data(), 256);
      int pkI = 0; for (int i = 0; i < 256; ++i) if (std::fabs(L[i]) > std::fabs(L[pkI])) pkI = i;
      CHECK(pkI == 10 + Engine::kLatency, "latency is constant with saturation %s: impulse at 10 emerges at %d (expect %d)", on ? "ON (0 dB drive)" : "OFF", pkI, 10 + Engine::kLatency); } }
  // 6. block-size independence with every effect on, mono-legato lead, bend, long reverb
  { float v[kNumParams]; programValues(1, v); v[satOn] = 1; v[choOn] = 1; v[dlyOn] = 1; v[revOn] = 1; v[imgOn] = 1;
    std::vector<Ev> evs = { {1000,0,60,.8f}, {9000,0,67,.7f}, {15000,2,500,0}, {26000,1,67,0}, {30000,1,60,0}, {40000,0,72,.9f}, {52000,1,72,0} };
    Out a = run(v, 48000, 64, 96000, evs), b = run(v, 48000, 480, 96000, evs), c = run(v, 48000, 1023, 96000, evs), d = run(v, 48000, 37, 96000, evs); double d1 = 0, d2 = 0;
    for (size_t i = 0; i < a.L.size(); ++i) { d1 = std::max(d1, (double)std::fabs(a.L[i] - b.L[i])); d2 = std::max(d2, (double)std::max(std::fabs(a.R[i] - c.R[i]), std::fabs(a.L[i] - d.L[i]))); }
    CHECK(d1 < 1e-6 && d2 < 1e-6, "output identical for host block sizes 64 / 480 vs 1023 / 37 (odd sizes, all FX on): max diff %.2e / %.2e", d1, d2); }
  // 7. CPU: 8-voice chord on Warm Soul Lead (poly) with full FX chain
  { float v[kNumParams]; programValues(2, v); v[satOn] = 1; v[choOn] = 1; v[dlyOn] = 1; v[revOn] = 1; v[imgOn] = 1; std::vector<Ev> evs;
    for (int k = 0; k < 8; ++k) evs.push_back({0, 0, 48 + k * 3, .8f });
    auto t0 = std::chrono::steady_clock::now(); Out o = run(v, 48000, 512, 480000, evs); double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); float pk;
    CHECK(finiteBounded(o, pk) && sec < 4.0, "CPU: 8-voice 'Slow Saw Cloud' (7 unison) + full FX, 10 s rendered in %.2f s (%.1f%% of one core)", sec, sec * 10.0); }
  std::printf("\n%s (%d failures)\n", fails ? "SOME ENGINE TESTS FAILED" : "ALL ENGINE TESTS PASSED", fails);
  return fails != 0;
}
