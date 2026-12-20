#include "../Source/TranceEngine.h"
#include <chrono>
#include <cstdio>
#include <vector>
#include <cstring>
int main()
{
    const double sr = 44100; const int block = 512, blocks = (int)(sr * 6 / block);
    const char* names[] = { "Low", "Medium", "High", "Ultra" };
    for (int q = 0; q < 4; ++q)
    {
        tr::Engine e; e.prepare (sr);
        tr::Params p; p.unison = 8; p.detune = 0.4f; p.f1drive = 0.5f; p.f2On = true; p.lfoDepth = 0.2f; p.rel = 1.f;
        e.setParams (p, tr::qualityFor (q));
        std::vector<float> L (block), R (block), out; double peak = 0; bool bad = false;
        auto t0 = std::chrono::high_resolution_clock::now();
        for (int b = 0; b < blocks; ++b)
        {
            if (b == 0) for (int n : { 48, 55, 60, 64, 67, 72, 76, 79, 84, 88, 91, 95 }) e.noteOn (n, 0.8f);
            if (b == blocks * 2 / 3) e.allNotesOff();
            std::memset (L.data(), 0, block * 4); std::memset (R.data(), 0, block * 4);
            e.render (L.data(), R.data(), block);
            for (int i = 0; i < block; ++i)
            {
                if (!std::isfinite (L[i]) || !std::isfinite (R[i])) bad = true;
                peak = std::max (peak, (double) std::max (std::fabs (L[i]), std::fabs (R[i])));
                if (q == 3) { out.push_back (L[i]); out.push_back (R[i]); }
            }
        }
        double secs = std::chrono::duration<double> (std::chrono::high_resolution_clock::now() - t0).count();
        std::printf ("%-6s  12-note chord, 8 unison: %.2f%% of one core (sandbox)  peak %.2f  nan=%d  voices-left=%d\n",
                     names[q], 100.0 * secs / (blocks * block / sr), peak, (int) bad, e.activeVoices());
        if (q == 3) { FILE* f = fopen ("/tmp/ultra.raw", "wb"); fwrite (out.data(), 4, out.size(), f); fclose (f); }
    }
}
