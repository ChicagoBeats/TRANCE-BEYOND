// Chorus -> phaser -> delay, then pan. Every effect is silent at mix 0.
#pragma once
#include <cmath>
#include <vector>
#include <algorithm>
namespace tr {
struct FxSettings { float chMix, chRate, chWidth, phMix, phFreq, phFeed, dlyMix, dlyTime, dlyFeed, pan; };
class FxRack
{
public:
    void prepare (double rate)
    {
        sr = (float) rate;
        for (int c = 0; c < 2; ++c) { ch[c].assign ((size_t) (sr * 0.05f) + 4, 0.f); dl[c].assign ((size_t) (sr * 1.6f) + 4, 0.f); last[c] = 0.f; for (auto& z : ap[c]) z = 0.f; }
        chPos = dlPos = 0; chPh = phPh = 0.f; time = 0.35f;
    }
    void process (float* L, float* R, int n, const FxSettings& s)
    {
        if (ch[0].empty()) return;
        float* io[2] = { L, R };
        const int cn = (int) ch[0].size(), dn = (int) dl[0].size();
        for (int i = 0; i < n; ++i)
        {
            chPh = std::fmod (chPh + s.chRate / sr, 1.f);
            phPh = std::fmod (phPh + 0.3f / sr, 1.f);
            time += (s.dlyTime - time) * 0.0005f;                 // glide, so turning Time never clicks
            for (int c = 0; c < 2; ++c)
            {
                float x = io[c][i];
                ch[c][(size_t) chPos] = x;
                const float mod = std::sin (6.2831853f * (chPh + 0.25f * (float) c));
                x += s.chMix * (read (ch[c], chPos, (0.012f + 0.008f * s.chWidth * mod) * sr) - x * 0.3f);

                const float f = std::min (s.phFreq * std::pow (2.f, std::sin (6.2831853f * phPh)), sr * 0.4f);
                const float t = std::tan (3.14159265f * f / sr), a = (t - 1.f) / (t + 1.f);
                float y = x + last[c] * s.phFeed;
                for (auto& z : ap[c]) { const float o = a * y + z; z = y - a * o; y = o; }
                last[c] = y;
                x += s.phMix * (y - x) * 0.5f;

                const float echo = read (dl[c], dlPos, time * sr);
                dl[c][(size_t) dlPos] = x + echo * s.dlyFeed;
                x += echo * s.dlyMix;
                io[c][i] = x * std::min (1.f, c == 0 ? 1.f - s.pan : 1.f + s.pan);
            }
            chPos = (chPos + 1) % cn; dlPos = (dlPos + 1) % dn;
        }
    }
private:
    static float read (const std::vector<float>& b, int pos, float delay)
    {
        const int n = (int) b.size();
        float p = (float) pos - std::max (1.f, std::min (delay, (float) n - 2.f));
        if (p < 0.f) p += (float) n;
        const int i = (int) p % n;
        return b[(size_t) i] + (p - std::floor (p)) * (b[(size_t) ((i + 1) % n)] - b[(size_t) i]);
    }
    std::vector<float> ch[2], dl[2];
    float ap[2][4] {}, last[2] {}, sr = 44100.f, chPh = 0.f, phPh = 0.f, time = 0.35f;
    int chPos = 0, dlPos = 0;
};
}
