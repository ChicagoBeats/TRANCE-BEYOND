#pragma once
#include "Common.h"
namespace trance {
// Exponential ADSR. Every transition starts from the current level, so retrigger/steal never jumps.
struct Adsr {
  enum Stage { Idle, Attack, Decay, Sustain, Release } stage = Idle;
  float level = 0, a = .01f, d = .2f, s = .8f, r = .4f; double sr = 44100;
  float ca = 0, cd = 0, cr = 0;
  void prepare(double rate) { sr = rate; update(); }
  void setParams(float aS, float dS, float sus, float rS) { a = std::max(aS, .001f); d = std::max(dS, .001f); s = clampf(sus, 0, 1); r = std::max(rS, .002f); update(); }
  void update() { ca = coef(a); cd = coef(d); cr = coef(r); }
  float coef(float sec) const { return 1.f - std::exp(-4.6f / (float)(sr * sec)); } // ~-40 dB (99%) in 'sec'
  void noteOn() { stage = Attack; }
  void noteOff() { if (stage != Idle) stage = Release; }
  void kill() { stage = Idle; level = 0; }
  bool active() const { return stage != Idle; }
  float next() {
    switch (stage) {
      case Attack: level += ca * (1.2f - level); if (level >= 1.f) { level = 1.f; stage = Decay; } break;
      case Decay: level += cd * (s - level); if (level - s < 1e-4f) { level = s; stage = Sustain; } break;
      case Sustain: level = s; break;
      case Release: level += cr * (0.f - level); if (level < 1e-5f) { level = 0; stage = Idle; } break;
      default: break; }
    return level;
  }
};
} // namespace trance
