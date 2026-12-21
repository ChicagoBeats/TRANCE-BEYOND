// Validates every factory preset and fuzzes the engine - no JUCE needed.
//   g++ -O2 -std=c++17 tools/preset_test.cpp -o preset_test && ./preset_test
#include "../Source/Banks.h"
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(c, ...) do { if (! (c)) { ++failures; std::printf ("FAIL: "); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

struct Result { double peak = 0; bool bad = false; int left = 0; };

static Result run (const float* raw, double sr, int block, double holdSec, bool waitForIdle)
{
    tr::Engine e; e.prepare (sr);
    const tr::Params p = tr::makeParams (raw);
    e.setParams (p, tr::makeQuality (raw));
    std::vector<float> L ((size_t) block), R ((size_t) block);
    Result r;
    const int holdBlocks = (int) (sr * holdSec / block) + 1;
    const int relBlocks  = waitForIdle ? (int) (sr * (p.rel * 2.4 + 0.5) / block) + 1 : 2;
    for (int n : { 48, 55, 60, 64, 67, 72, 76, 79, 84, 88, 91, 95 }) e.noteOn (n, 0.8f);
    for (int b = 0; b < holdBlocks + relBlocks; ++b)
    {
        if (b == holdBlocks) e.allNotesOff();
        std::fill (L.begin(), L.end(), 0.f); std::fill (R.begin(), R.end(), 0.f);
        e.render (L.data(), R.data(), block);
        for (int i = 0; i < block; ++i)
        {
            if (! std::isfinite (L[(size_t) i]) || ! std::isfinite (R[(size_t) i])) r.bad = true;
            if (b < holdBlocks) r.peak = std::max (r.peak, (double) std::max (std::fabs (L[(size_t) i]), std::fabs (R[(size_t) i])));
        }
    }
    r.left = e.activeVoices();
    return r;
}

int main()
{
    // ---- 1. parameter table ----------------------------------------------------------------
    const char* expect[tr::kNumParams] = { "vol","atk","dec","sus","rel","f1cut","f1res","f1drive","f1env","f2cut","f2res",
                                           "fine","detune","spread","lfoRate","lfoDepth","unison","subOct","wave","quality","subOn","f1On","f2On","reverb",
                                           "chMix","chRate","chWidth","phMix","phFreq","phFeed","dlyMix","dlyTime","dlyFeed","rvSize","rvWidth","pan","chOn","phOn","dlyOn","rvOn",
                                           "dist","crush","ring","trem","autoPan","flange",
                                           "arpOn","arpHold","arpRate","arpPat","arpOct","arpGate","bpm","seqOn","mono","glide","poly",
                                           "smpMix","smpTune","smpLoop","macroOn","fieldX","fieldY","wander" };
    std::set<std::string> ids;
    for (int i = 0; i < tr::kNumParams; ++i)
    {
        const auto& s = tr::kSpecs[i];
        CHECK (std::strcmp (s.id, expect[i]) == 0, "param %d id is '%s', expected '%s'", i, s.id, expect[i]);
        CHECK (ids.insert (s.id).second, "duplicate id %s", s.id);
        CHECK (s.lo < s.hi && s.def >= s.lo && s.def <= s.hi, "bad range for %s", s.id);
        CHECK (s.skew > 0.f, "bad skew for %s", s.id);
    }

    // ---- 2. every preset: names, ids, ranges, then audio at every quality ---------------------
    const auto& pre = tr::presets();
    std::set<std::string> names;
    int presetRuns = 0;
    for (size_t k = 0; k < pre.size(); ++k)
    {
        const auto& pr = pre[k];
        CHECK (pr.name && *pr.name, "preset %zu has no name", k);
        CHECK (names.insert (pr.name).second, "duplicate preset name %s", pr.name);
        std::set<int> seen;
        for (const auto& pv : pr.v)
        {
            CHECK (pv.param >= 0 && pv.param < tr::kNumParams, "%s: bad param index %d", pr.name, pv.param);
            if (pv.param < 0 || pv.param >= tr::kNumParams) continue;
            const auto& s = tr::kSpecs[pv.param];
            CHECK (pv.param != tr::pQuality, "%s sets quality (must stay a user setting)", pr.name);
            CHECK (seen.insert (pv.param).second, "%s sets %s twice", pr.name, s.id);
            CHECK (std::isfinite (pv.v) && pv.v >= s.lo && pv.v <= s.hi, "%s: %s = %g outside %g..%g", pr.name, s.id, (double) pv.v, (double) s.lo, (double) s.hi);
            if (s.kind != tr::kFloat) CHECK (pv.v == std::floor (pv.v), "%s: %s = %g must be a whole number", pr.name, s.id, (double) pv.v);
        }
        float target[tr::kNumParams];
        tr::presetTargets (pr, target);
        for (int q = 0; q < 4; ++q)
            for (double sr : { 44100.0, 48000.0, 96000.0 })
                for (int block : { 1, 7, 64, 512, 2048 })
                {
                    if (block == 1 && (q > 1 || sr > 48000.0)) continue;      // block=1 is slow; sample a subset
                    float raw[tr::kNumParams]; std::memcpy (raw, target, sizeof raw); raw[tr::pQuality] = (float) q;
                    const bool full = (block == 512 && sr == 44100.0);
                    const Result r = run (raw, sr, block, full ? 2.0 : 0.4, full);
                    ++presetRuns;
                    CHECK (! r.bad, "%s q%d sr%.0f block%d: NaN/Inf in output", pr.name, q, sr, block);
                    CHECK (r.peak > 1e-3, "%s q%d sr%.0f block%d: silent (peak %g)", pr.name, q, sr, block, r.peak);
                    CHECK (r.peak <= 1.0001, "%s q%d sr%.0f block%d: peak %g exceeds 1.0", pr.name, q, sr, block, r.peak);
                    if (full) CHECK (r.left == 0, "%s q%d: %d voices stuck after release", pr.name, q, r.left);
                }
        std::printf ("preset %-13s ok\n", pr.name);
    }

    // ---- 2b. banks: every Trinity sound, every generated category, stepping and ids ---------------
    {
        int bankRuns = 0, total = 0;
        for (int b = 0; b < tr::kNumBanks; ++b)
            for (int c = 0; c < tr::numCategories (b); ++c)
            {
                CHECK (! tr::categoryName (b, c).empty(), "bank %d cat %d has no name", b, c);
                CHECK (tr::count (b, c) > 0, "bank %d cat %d is empty", b, c);
                const bool full = (b == tr::bTrinity);
                for (int i = 0; i < std::min (tr::count (b, c), b >= tr::bUniverse ? 25 : 1000000); ++i)
                {
                    const tr::Ref r { b, c, i };
                    ++total;
                    CHECK (! tr::presetName (r).empty(), "bank %d cat %d idx %d has no name", b, c, i);
                    float v[tr::kNumParams]; tr::presetValues (r, v);
                    for (int p = 0; p < tr::kNumParams; ++p)
                        CHECK (std::isfinite (v[p]) && v[p] >= tr::kSpecs[p].lo && v[p] <= tr::kSpecs[p].hi, "%s: %s = %g out of range", tr::presetName (r).c_str(), tr::kSpecs[p].id, (double) v[p]);
                    tr::Ref back; CHECK (tr::parseRef (tr::refId (r), back) && back == r, "ref id round trip failed %s", tr::refId (r).c_str());
                    CHECK (tr::step (tr::step (r, 1), -1) == r, "step +1 then -1 is not identity at %s", tr::refId (r).c_str());
                    if (full || i % 25 == 0)
                    {
                        const Result res = run (v, 48000.0, 256, 0.25, false);
                        CHECK (! res.bad && res.peak <= 1.0001, "%s: bad=%d peak=%g", tr::presetName (r).c_str(), (int) res.bad, res.peak);
                        ++bankRuns;
                    }
                }
            }
        // stepping walks every preset of a bank exactly once and wraps
        for (int b = 0; b < tr::kNumBanks; ++b)
        {
            if (b >= tr::bUniverse) continue;
            tr::Ref r { b, 0, 0 }; const int n = tr::bankTotal (b);
            for (int k = 0; k < n; ++k) r = tr::step (r, 1);
            CHECK (r == tr::Ref ({ b, 0, 0 }), "bank %d: %d forward steps did not wrap to the start", b, n);
        }
        std::printf ("banks: %d presets across %d banks, %d audio renders\n", total, (int) tr::kNumBanks, bankRuns);
    }

    // ---- 3. fuzz: random legal parameter sets must never produce NaN/Inf or clip past 1.0 ----------
    uint32_t rng = 12345u;
    auto rnd = [&] { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float) (rng & 0xffffff) / (float) 0x1000000; };
    for (int it = 0; it < 400; ++it)
    {
        float raw[tr::kNumParams];
        for (int i = 0; i < tr::kNumParams; ++i)
        {
            const auto& s = tr::kSpecs[i];
            float v = s.lo + rnd() * (s.hi - s.lo);
            if (rnd() < 0.15f) v = s.lo; else if (rnd() < 0.15f) v = s.hi;   // hit the extremes often
            if (s.kind != tr::kFloat) v = std::floor (v + 0.5f);
            raw[i] = v;
        }
        const Result r = run (raw, rnd() < 0.5f ? 44100.0 : 48000.0, 1 + (int) (rnd() * 1500), 0.3, false);
        CHECK (! r.bad && r.peak <= 1.0001, "fuzz %d: bad=%d peak=%g", it, (int) r.bad, r.peak);
    }
    // garbage in (NaN / huge / negative) must be sanitised, not crash
    {
        float raw[tr::kNumParams];
        for (int i = 0; i < tr::kNumParams; ++i) raw[i] = (i % 3 == 0) ? NAN : (i % 3 == 1 ? 1e30f : -1e30f);
        const Result r = run (raw, 44100.0, 256, 0.3, false);
        CHECK (! r.bad, "garbage parameters produced NaN/Inf");
    }

    std::printf ("\n%zu presets, %d audio runs, 400 fuzz sets: %s\n", pre.size(), presetRuns, failures ? "FAILED" : "ALL PASSED");
    return failures ? 1 : 0;
}
