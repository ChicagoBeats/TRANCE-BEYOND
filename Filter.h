#pragma once
#include "Common.h"
namespace trance {
enum class FilterType { LP, HP, BP, Notch, Ladder };

// Zero-delay-feedback (TPT) state-variable filter with soft input drive. Stable up to Q~50 at any cutoff <= 0.45 fs.
struct SVF {
  float g = 0, k = 1, a1 = 0, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0;
  void reset() { ic1 = ic2 = 0; }
  void set(float hz, float res01, double sr) {
    hz = clampf(hz, 16.f, (float)sr * 0.45f);
    g = (float)std::tan(kPi * hz / sr);
    float q = 0.5f + res01 * res01 * 24.f;           // 0.5 .. 24.5
    k = 1.f / q; a1 = 1.f / (1.f + g * (g + k)); a2 = g * a1; a3 = g * a2;
  }
  float process(float x, FilterType t) {
    float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
    ic1 = flushDenormal(2.f * v1 - ic1); ic2 = flushDenormal(2.f * v2 - ic2);
    switch (t) { case FilterType::HP: return x - k * v1 - v2; case FilterType::BP: return v1;
                 case FilterType::Notch: return x - k * v1; default: return v2; }
  }
};
// 4-pole ladder, tanh per stage, one-sample-delay resonance feedback. Bounded by the tanh stages.
struct Ladder {
  float s[4] = {0, 0, 0, 0}, G = 0, k = 0, y4 = 0;
  void reset() { s[0] = s[1] = s[2] = s[3] = 0; y4 = 0; }
  void set(float hz, float res01, double sr) {
    hz = clampf(hz, 16.f, (float)sr * 0.45f);
    float g = (float)std::tan(kPi * hz / sr); G = g / (1.f + g); k = res01 * 3.95f;
  }
  float process(float x, float drive) {
    float in = std::tanh(drive * x - k * y4);
    for (int i = 0; i < 4; ++i) { float v = (in - s[i]) * G, y = v + s[i]; s[i] = flushDenormal(y + v); in = std::tanh(y); }
    y4 = in; return in;
  }
};
} // namespace trance
