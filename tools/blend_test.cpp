// Tests the two features blended in from the web version: the one-shot sampler and the 8-macro field. No JUCE needed.
//   g++ -O2 -std=c++17 tools/blend_test.cpp -o blend_test && ./blend_test
#include "../Source/Presets.h"
#include "../Source/Macros.h"
#include <cstdio>
#include <vector>
#include <memory>

static int failures = 0;
#define CHECK(c, ...) do { if (! (c)) { ++failures; std::printf ("FAIL: "); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

static std::shared_ptr<const tr::Sample> makeSample (double sr, double secs, double hz)
{
    auto s = std::make_shared<tr::Sample>(); s->sr = sr; s->root = 60;
    const int n = (int) (sr * secs);
    for (int i = 0; i < n; ++i) { const float v = (float) (std::sin (6.2831853 * hz * i / sr) * std::exp (-3.0 * i / n)); s->L.push_back (v); s->R.push_back (v * 0.8f); }
    return s;
}
struct Out { double peak = 0, tail = 0; bool bad = false; };
static Out render (tr::Engine& e, int blocks, int block = 256)
{
    Out o; std::vector<float> L ((size_t) block), R ((size_t) block);
    for (int b = 0; b < blocks; ++b)
    {
        std::fill (L.begin(), L.end(), 0.f); std::fill (R.begin(), R.end(), 0.f);
        e.render (L.data(), R.data(), block);
        for (int i = 0; i < block; ++i)
        {
            if (! std::isfinite (L[(size_t) i]) || ! std::isfinite (R[(size_t) i])) o.bad = true;
            const double a = std::max (std::fabs (L[(size_t) i]), std::fabs (R[(size_t) i]));
            o.peak = std::max (o.peak, a); if (b >= blocks - 4) o.tail = std::max (o.tail, a);
        }
    }
    return o;
}

int main()
{
    // ---- macro field ----------------------------------------------------------------------
    int outOfRange = 0;
    for (int xi = 0; xi <= 100; ++xi) for (int yi = 0; yi <= 100; ++yi)
    {
        const auto k = tr::macroField (xi / 100.f, yi / 100.f);
        for (int i = 0; i < 8; ++i) if (! (k.m[i] >= 0.f && k.m[i] <= 1.f)) ++outOfRange;
        const auto f = tr::macroEffect (k);
        const float all[] = { f.cutMul, f.resMul, f.detMul, f.dlyTimeMul, f.dlyMixMul, f.dlyFeedMul, f.reverbMul, f.motion };
        for (float v : all) if (! std::isfinite (v) || v < 0.f || v > 9.f) ++outOfRange;
    }
    CHECK (outOfRange == 0, "macro values / effects out of range: %d", outOfRange);
    const auto n = tr::MacroFx {};
    CHECK (n.cutMul == 1.f && n.resMul == 1.f && n.detMul == 1.f && n.motion == 0.f && n.reverbMul == 1.f, "default MacroFx must be neutral");
    { const auto a = tr::macroField (0.2f, 0.7f), b = tr::macroField (0.2f, 0.7f); CHECK (a.m[3] == b.m[3], "terrain must be deterministic"); }
    // reference values worked out by hand from the web formula  .5+.5*sin(x*(2+i*.7)*3+i)*cos(y*(2.3+i*.5)*3+i*1.7)
    CHECK (std::fabs (tr::macroTerrain (0, 0.5f, 0.5f) - (0.5 + 0.5 * std::sin (0.5 * 2 * 3) * std::cos (0.5 * 2.3 * 3))) < 1e-5, "terrain 0 formula");
    CHECK (std::fabs (tr::macroTerrain (7, 0.3f, 0.9f) - (0.5 + 0.5 * std::sin (0.3 * (2 + 4.9) * 3 + 7) * std::cos (0.9 * (2.3 + 3.5) * 3 + 11.9))) < 1e-5, "terrain 7 formula");

    // ---- sampler ----------------------------------------------------------------------------
    const double sr = 44100;
    { // no sample / mix 0 -> identical to the old engine
        tr::Engine a, b; a.prepare (sr); b.prepare (sr);
        tr::Params p; p.sampleMix = 0.f; a.setParams (p, tr::qualityFor (2)); b.setParams (p, tr::qualityFor (2));
        b.setSample (makeSample (sr, 1.0, 440));
        a.noteOn (60, 0.8f); b.noteOn (60, 0.8f);
        const auto oa = render (a, 40), ob = render (b, 40);
        CHECK (std::fabs (oa.peak - ob.peak) < 1e-9, "mix 0 must ignore a loaded sample (%f vs %f)", oa.peak, ob.peak);
    }
    { // sample only (sub, filter 1 wide open): audible, finite, ends by itself when not looping
        tr::Engine e; e.prepare (sr); e.setSample (makeSample (sr, 0.25, 300));
        tr::Params p; p.sampleMix = 1.f; p.subOn = false; p.f1cut = 20000.f; p.sus = 1.f; p.atk = 0.001f; p.unison = 1; p.rel = 0.05f; p.wave = 3;
        p.lfoDepth = 0.f; e.setParams (p, tr::qualityFor (2)); e.noteOn (60, 1.f);
        const auto o = render (e, 80);                       // ~0.46 s, sample is 0.25 s
        CHECK (! o.bad && o.peak > 0.02, "sample must be audible (peak %f)", o.peak);
        CHECK (o.tail < o.peak * 0.05, "one-shot must stop after the sample ends (tail %f peak %f)", o.tail, o.peak);
        tr::Engine l; l.prepare (sr); l.setSample (makeSample (sr, 0.25, 300));
        auto pl = p; pl.sampleLoop = true; l.setParams (pl, tr::qualityFor (2)); l.noteOn (60, 1.f);
        const auto ol = render (l, 80);
        CHECK (ol.tail > 0.005, "looped sample must keep sounding (tail %f)", ol.tail);
    }
    { // pitch: one octave up plays twice as fast, so a decaying sample ends sooner
        tr::Engine lo, hi; lo.prepare (sr); hi.prepare (sr);
        lo.setSample (makeSample (sr, 0.5, 200)); hi.setSample (makeSample (sr, 0.5, 200));
        tr::Params p; p.sampleMix = 1.f; p.subOn = false; p.f1cut = 20000.f; p.sus = 1.f; p.unison = 1; p.wave = 3; p.atk = 0.001f; p.rel = 0.02f;
        lo.setParams (p, tr::qualityFor (2)); hi.setParams (p, tr::qualityFor (2)); lo.noteOn (60, 1.f); hi.noteOn (72, 1.f);
        render (lo, 56); render (hi, 56);                      // ~0.65 s
        const auto a = render (lo, 4), b = render (hi, 4);
        CHECK (b.tail < a.tail * 0.2 + 1e-4 || b.peak < 1e-4, "higher note should finish the sample earlier");
    }

    // ---- macros inside the engine ------------------------------------------------------------
    { // closing the filter via macros makes the output quieter than opening it
        auto go = [&] (float cutMul) { tr::Engine e; e.prepare (sr); tr::Params p; p.f1cut = 2000.f; p.macCut = cutMul; p.wave = 0; p.unison = 3;
                                       e.setParams (p, tr::qualityFor (2)); e.noteOn (72, 1.f); return render (e, 60).peak; };
        CHECK (go (0.15f) < go (4.f), "macro cutoff multiplier must change the sound");
    }
    { // all 8 macros at hostile positions with every quality: no NaN
        for (int q = 0; q < 4; ++q) for (float x : { 0.f, 0.37f, 1.f }) for (float y : { 0.f, 0.81f, 1.f })
        {
            const auto f = tr::macroEffect (tr::macroField (x, y));
            tr::Engine e; e.prepare (sr); tr::Params p; p.macCut = f.cutMul; p.macRes = f.resMul; p.macDet = f.detMul; p.macMotion = f.motion; p.lfoRate = 8.f; p.f1res = 0.95f;
            e.setParams (p, tr::qualityFor (q)); for (int nn : { 40, 52, 64, 76 }) e.noteOn (nn, 0.9f);
            const auto o = render (e, 40); CHECK (! o.bad && o.peak < 4.0, "macro fuzz q=%d x=%.2f y=%.2f peak %f", q, x, y, o.peak);
        }
    }
    // ---- parameter table -----------------------------------------------------------------------
    CHECK (tr::kSpecs[tr::pSmpMix].def == 0.f && tr::kSpecs[tr::pMacroOn].def == 0.f && tr::kSpecs[tr::pWander].def == 0.f, "blend features must default to OFF so existing sounds are unchanged");
    { float raw[tr::kNumParams]; for (int i = 0; i < tr::kNumParams; ++i) raw[i] = tr::kSpecs[i].def;
      raw[tr::pSmpMix] = 0.7f; raw[tr::pSmpTune] = 5.f; raw[tr::pSmpLoop] = 1.f;
      const auto p = tr::makeParams (raw); CHECK (p.sampleMix == 0.7f && p.sampleTune == 5.f && p.sampleLoop, "makeParams must carry the sampler settings"); }

    std::printf (failures ? "%d FAILURE(S)\n" : "blend_test: all checks passed\n", failures);
    return failures ? 1 : 0;
}
