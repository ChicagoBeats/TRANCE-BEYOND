#include "../Source/Perform.h"
#include "../Source/FxRack.h"
#include <cstdio>
#include <vector>
#include <cmath>
static int fails = 0;
#define CHECK(c) do { if (! (c)) { ++fails; std::printf ("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
static float run (tr::Engine& e, tr::Performer& p, int n)
{
    std::vector<float> L ((size_t) n, 0.f), R ((size_t) n, 0.f); float pk = 0.f;
    for (int d = 0; d < n;) { const int s = p.process (e, n - d); e.render (L.data() + d, R.data() + d, s); p.advance (s); d += s; }
    for (float x : L) { CHECK (std::isfinite (x)); pk = std::max (pk, std::fabs (x)); }
    return pk;
}
int main()
{
    tr::Engine e; tr::Performer p; tr::Params pr; pr.rel = 0.01f; pr.glide = 0.f;
    e.prepare (48000); p.prepare (48000, e); e.setParams (pr, tr::qualityFor (2));
    tr::PerfSettings s; s.arpOn = true; p.set (s, e);
    CHECK (p.noteOn (60, 0.8f)); p.noteOn (64, 0.8f);
    CHECK (run (e, p, 48000) > 0.01f);
    p.noteOff (60, e, false); p.noteOff (64, e, false); run (e, p, 9600);
    CHECK (e.activeVoices() == 0);
    s.arpOn = false; s.seqOn = true; p.set (s, e); CHECK (run (e, p, 48000) > 0.01f); CHECK (p.currentStep.load() >= 0);
    s.seqOn = false; p.set (s, e); run (e, p, 9600); CHECK (e.activeVoices() == 0);
    pr.mono = 2; pr.glide = 0.3f; e.setParams (pr, tr::qualityFor (2));
    e.noteOn (60, 1); e.noteOn (67, 1); run (e, p, 4800); CHECK (e.activeVoices() == 1);
    e.noteOff (67); run (e, p, 4800); CHECK (e.activeVoices() == 1);
    e.noteOff (60); run (e, p, 9600); CHECK (e.activeVoices() == 0);
    pr.mono = 0; pr.poly = 1; e.setParams (pr, tr::qualityFor (2)); e.noteOn (60, 1); e.noteOn (64, 1); CHECK (e.activeVoices() == 1);
    tr::FxRack fx; fx.prepare (48000); std::vector<float> L (48000), R (48000);
    for (int i = 0; i < 48000; ++i) L[(size_t) i] = R[(size_t) i] = std::sin (i * 0.05f) * 0.5f;
    fx.process (L.data(), R.data(), 48000, { 1, 1, .5f, 1, 800, .5f, 1, .3f, .5f, 0, 1, 1, 1, 1, 1, 1 });
    for (float x : L) CHECK (std::isfinite (x) && std::fabs (x) < 20.f);
    std::printf (fails ? "%d failures\n" : "perform tests passed\n", fails); return fails ? 1 : 0;
}
