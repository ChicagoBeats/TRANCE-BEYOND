#pragma once
#include "Common.h"
namespace trance {
enum class Wave { Saw, Square, Triangle, Sine };

// PolyBLEP residual for a unit step at t=0 with phase increment dt.
inline float polyBlep(float t, float dt) {
  if (t < dt) { t /= dt; return t + t - t * t - 1.f; }
  if (t > 1.f - dt) { t = (t - 1.f) / dt; return t * t + t + t + 1.f; }
  return 0.f;
}
// Band-limited oscillator: saw / pulse (PWM) / triangle (integrated BLEP square) / sine.
struct Osc {
  double ph = 0; float tri = 0;
  void reset(double p = 0) { ph = p; tri = 0; }
  float next(Wave w, double inc, float pw) {
    const float dt = (float)inc, t = (float)ph; float y = 0;
    switch (w) {
      case Wave::Saw: y = 2.f * t - 1.f - polyBlep(t, dt); break;
      case Wave::Square: y = pulse(t, dt, pw); break;
      case Wave::Triangle: { float sq = pulse(t, dt, 0.5f); tri = 0.999f * tri + 4.f * dt * sq; y = tri; break; }
      case Wave::Sine: y = (float)std::sin(2.0 * kPi * ph); break;
    }
    ph += inc; if (ph >= 1.0) ph -= 1.0;
    return y;
  }
  static float pulse(float t, float dt, float pw) {
    float y = t < pw ? 1.f : -1.f;
    y += polyBlep(t, dt);
    float t2 = t - pw; if (t2 < 0.f) t2 += 1.f;
    y -= polyBlep(t2, dt);
    return y;
  }
};
} // namespace trance
