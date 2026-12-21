// The eight macros of the web "Percentage Field", ported 1:1. JUCE-free so tools/blend_test.cpp can test it.
// One point (x, y) on the field gives eight values 0..1 (each follows its own terrain); they steer the sound:
//   OPEN / CLOSE  filter cutoff (+-3 octaves) and resonance     DISTANCE / FOG  reverb amount
//   MOTION        extra LFO movement on the cutoff             WIDTH           unison detune width
//   SPACE         delay time and level                         MEMORY          delay feedback
#pragma once
#include <cmath>
#include <algorithm>

namespace tr
{
inline const char* const* macroNames()
{
    static const char* const n[8] = { "OPEN", "CLOSE", "DISTANCE", "MOTION", "FOG", "WIDTH", "SPACE", "MEMORY" };
    return n;
}

inline float macroTerrain (int i, float x, float y)
{
    return 0.5f + 0.5f * std::sin (x * (2.f + (float) i * 0.7f) * 3.f + (float) i)
                       * std::cos (y * (2.3f + (float) i * 0.5f) * 3.f + (float) i * 1.7f);
}

struct Macros { float m[8]; };
inline Macros macroField (float x, float y)
{
    Macros k;
    for (int i = 0; i < 8; ++i) k.m[i] = macroTerrain (i, std::min (1.f, std::max (0.f, x)), std::min (1.f, std::max (0.f, y)));
    return k;
}

// Everything is a multiplier (or an addition for motion), so the default value of every field is "no change".
struct MacroFx { float cutMul = 1.f, resMul = 1.f, detMul = 1.f, motion = 0.f, dlyTimeMul = 1.f, dlyMixMul = 1.f, dlyFeedMul = 1.f, reverbMul = 1.f; };
inline MacroFx macroEffect (const Macros& k)
{
    MacroFx f;
    f.cutMul     = std::exp2 ((k.m[0] - k.m[1]) * 3.f);
    f.resMul     = 1.f - k.m[1] * 0.5f;
    f.motion     = k.m[3] * 0.5f;
    f.detMul     = 0.3f + k.m[5] * 1.4f;
    f.reverbMul  = 0.3f + k.m[2] + k.m[4];
    f.dlyTimeMul = 0.6f + k.m[6] * 0.8f;
    f.dlyMixMul  = 0.3f + k.m[6];
    f.dlyFeedMul = 0.5f + k.m[7];
    return f;
}
}
