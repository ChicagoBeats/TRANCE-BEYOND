#pragma once
// TRANCE DSP core: JUCE-free, header-only, no allocation/locks in process paths.
#include <cmath>
#include <cstdint>
#include <algorithm>
namespace trance {
constexpr double kPi = 3.14159265358979323846;
inline float flushDenormal(float x) { return std::fabs(x) < 1e-20f ? 0.f : x; }
inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float midiToHz(float n) { return 440.f * std::exp2((n - 69.f) / 12.f); }

// One-pole parameter smoother (call next() per sample).
struct Smoother {
  float v = 0, target = 0, a = 0.f;
  void prepare(double sr, float ms) { a = 1.f - std::exp(-1.f / (float)(sr * ms * 0.001)); }
  void reset(float x) { v = target = x; }
  void set(float x) { target = x; }
  float next() { v += a * (target - v); return v; }
};
// DC blocker (~5 Hz high-pass).
struct DcBlock {
  float x1 = 0, y1 = 0, R = 0.9995f;
  void prepare(double sr) { R = 1.f - (float)(2.0 * kPi * 5.0 / sr); }
  float process(float x) { float y = x - x1 + R * y1; x1 = x; y1 = flushDenormal(y); return y; }
  void reset() { x1 = y1 = 0; }
};
// Small deterministic RNG (audio-thread safe).
struct Rng { uint32_t s = 0x9E3779B9u;
  uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
  float uni() { return (u() >> 8) * (1.f / 16777216.f); }       // [0,1)
  float bi() { return uni() * 2.f - 1.f; } };                   // [-1,1)
} // namespace trance
