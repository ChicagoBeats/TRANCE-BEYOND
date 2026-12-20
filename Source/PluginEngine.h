#pragma once
// TRANCE plugin engine adapter. JUCE-free and header-only so it is unit-tested with plain g++ (tests/engine_tests.cpp).
// Plugin.cpp builds its parameters from specs() and feeds the raw values here once per block.
#include "dsp/SynthCore.h"
#include "dsp/Fx.h"
#include <vector>
#include <cstring>

namespace trance {

enum class Kind { Float, Int, Bool, Choice };
// choices: '|' separated names (Choice only). centre != 0 -> skewed slider with that value at its midpoint.
struct Spec { const char* id; const char* name; Kind kind; float mn, mx, def, centre; const char* choices; };

enum P : int {
  oWave, oPw, oWave2, oLevel2, oCents2, uni, det, spread, drift, sub, noise,
  fType, cutoff, res, drive, envAmt, keyTrack,
  aA, aD, aS, aR, fA, fD, fS, fR,
  lfoRate, lfoCut,
  vibRate, vibCents, vibDelay, vibFade, atVib, atCut,
  mono, legato, glide, bend, master,
  satOn, satDrive, satMode, satMix,
  choOn, choRate, choDepth, choMix,
  dlyOn, dlyTime, dlyFb, dlyMix,
  revOn, revRt60, revDamp, revMix,
  imgOn, imgWidth, outDb,
  kNumParams
};

#define TF(id, nm, mn, mx, df, c) { id, nm, Kind::Float, mn, mx, df, c, nullptr }
#define TI(id, nm, mn, mx, df)    { id, nm, Kind::Int, (float)(mn), (float)(mx), (float)(df), 0.f, nullptr }
#define TB(id, nm, df)            { id, nm, Kind::Bool, 0.f, 1.f, (float)(df), 0.f, nullptr }
#define TC(id, nm, list, n, df)   { id, nm, Kind::Choice, 0.f, (float)((n) - 1), (float)(df), 0.f, list }

inline const Spec* specs() {
  static const Spec t[] = {
    TC("wave",       "Osc1 Wave",        "Saw|Square|Triangle|Sine", 4, 0),
    TF("pw",         "Osc1 Pulse Width", .05f, .95f, .5f, 0.f),
    TC("wave2",      "Osc2 Wave",        "Saw|Square|Triangle|Sine", 4, 2),
    TF("osc2level",  "Osc2 Level",       0.f, 1.f, 0.f, 0.f),
    TF("osc2cents",  "Osc2 Detune ct",   -50.f, 50.f, 6.f, 0.f),
    TI("unison",     "Unison Voices",    1, 7, 3),
    TF("detune",     "Unison Detune ct", 0.f, 50.f, 12.f, 0.f),
    TF("spread",     "Stereo Spread",    0.f, 1.f, .7f, 0.f),
    TF("drift",      "Analog Drift",     0.f, 1.f, .15f, 0.f),
    TF("sub",        "Sub Level",        0.f, 1.f, 0.f, 0.f),
    TF("noise",      "Noise Level",      0.f, .5f, 0.f, 0.f),
    TC("ftype",      "Filter Type",      "LP|HP|BP|Notch|Ladder", 5, 0),
    TF("cutoff",     "Cutoff Hz",        20.f, 20000.f, 2500.f, 1000.f),
    TF("res",        "Resonance",        0.f, 1.f, .25f, 0.f),
    TF("drive",      "Filter Drive",     1.f, 8.f, 1.f, 0.f),
    TF("fenvamt",    "Filter Env Oct",   -4.f, 8.f, 3.f, 0.f),
    TF("keytrack",   "Key Track",        0.f, 1.f, .5f, 0.f),
    TF("amp_a",      "Amp Attack s",     .001f, 10.f, .01f, .2f),
    TF("amp_d",      "Amp Decay s",      .001f, 10.f, .3f, .2f),
    TF("amp_s",      "Amp Sustain",      0.f, 1.f, .8f, 0.f),
    TF("amp_r",      "Amp Release s",    .001f, 15.f, .5f, .3f),
    TF("flt_a",      "Filter Attack s",  .001f, 10.f, .01f, .2f),
    TF("flt_d",      "Filter Decay s",   .001f, 10.f, .4f, .2f),
    TF("flt_s",      "Filter Sustain",   0.f, 1.f, .3f, 0.f),
    TF("flt_r",      "Filter Release s", .001f, 15.f, .5f, .3f),
    TF("lforate",    "LFO Rate Hz",      .02f, 20.f, .3f, 1.f),
    TF("lfocut",     "LFO to Cutoff Oct",0.f, 4.f, 0.f, 0.f),
    TF("vibrate",    "Vibrato Rate Hz",  .1f, 10.f, 5.f, 0.f),
    TF("vibcents",   "Vibrato Depth ct", 0.f, 50.f, 0.f, 0.f),
    TF("vibdelay",   "Vibrato Delay s",  0.f, 5.f, 0.f, 0.f),
    TF("vibfade",    "Vibrato Fade-in s",.01f, 5.f, .3f, 0.f),
    TF("atvib",      "Aftertouch Vib ct",0.f, 50.f, 0.f, 0.f),
    TF("atcut",      "Aftertouch Cut Oct",0.f, 4.f, 0.f, 0.f),
    TB("mono",       "Mono",             0),
    TB("legato",     "Legato (mono)",    1),
    TF("glide",      "Glide s",          0.f, 2.f, 0.f, .2f),
    TI("bendrange",  "Bend Range st",    0, 24, 2),
    TF("master",     "Master Level",     0.f, 1.f, .5f, 0.f),
    TB("sat_on",     "Saturation On",    0),
    TF("sat_drive",  "Saturation Drive dB", 0.f, 36.f, 6.f, 0.f),
    TC("sat_mode",   "Saturation Mode",  "Tube|Tape", 2, 0),
    TF("sat_mix",    "Saturation Mix",   0.f, 1.f, 1.f, 0.f),
    TB("cho_on",     "Chorus On",        0),
    TF("cho_rate",   "Chorus Rate Hz",   .02f, 8.f, .8f, 0.f),
    TF("cho_depth",  "Chorus Depth ms",  0.f, 8.f, 3.f, 0.f),
    TF("cho_mix",    "Chorus Mix",       0.f, 1.f, .4f, 0.f),
    TB("dly_on",     "Tape Delay On",    0),
    TF("dly_time",   "Delay Time ms",    20.f, 1500.f, 340.f, 300.f),
    TF("dly_fb",     "Delay Feedback",   0.f, .92f, .4f, 0.f),
    TF("dly_mix",    "Delay Mix",        0.f, 1.f, .25f, 0.f),
    TB("rev_on",     "Reverb On",        0),
    TF("rev_rt60",   "Reverb RT60 s",    .1f, 30.f, 2.2f, 3.f),
    TF("rev_damp",   "Reverb HF Damping",0.f, 1.f, .5f, 0.f),
    TF("rev_mix",    "Reverb Mix",       0.f, 1.f, .3f, 0.f),
    TB("img_on",     "Imager On",        0),
    TF("img_width",  "Stereo Width",     0.f, 2.f, 1.2f, 0.f),
    TF("out_db",     "Output Gain dB",   -24.f, 12.f, 0.f, 0.f),
  };
  static_assert(sizeof(t) / sizeof(t[0]) == kNumParams, "spec table must match enum P");
  return t;
}
#undef TF
#undef TI
#undef TB
#undef TC

inline void defaultValues(float* out) { for (int i = 0; i < kNumParams; ++i) out[i] = specs()[i].def; }

// ---- Factory programs (sparse overrides on top of the defaults). Built from the reference patches in tests/. NOT auditioned. ----
struct KV { int i; float v; };
struct Program { const char* name; std::vector<KV> kv; };
inline const std::vector<Program>& programs() {
  static const std::vector<Program> t = {
    { "Init (dry)", {} },
    { "Warm Soul Lead", { {oWave,0}, {oWave2,2}, {oLevel2,.7f}, {oCents2,6}, {uni,2}, {det,5}, {spread,.35f}, {drift,.25f}, {fType,0}, {cutoff,2600}, {res,.22f},
        {envAmt,.35f}, {keyTrack,.4f}, {fA,.02f}, {fD,.5f}, {fS,.4f}, {fR,.6f}, {aA,.035f}, {aD,.65f}, {aS,.82f}, {aR,.85f}, {sub,.05f}, {master,.35f},
        {vibRate,4.8f}, {vibCents,9}, {vibDelay,.45f}, {vibFade,.4f}, {atVib,10}, {atCut,.5f}, {mono,1}, {legato,1}, {glide,.06f},
        {satOn,1}, {satDrive,4}, {satMix,.5f}, {choOn,1}, {choMix,.2f}, {dlyOn,1}, {dlyMix,.12f}, {revOn,1}, {revRt60,2.5f}, {revMix,.2f} } },
    { "Slow Saw Cloud (Pad)", { {uni,7}, {det,14}, {spread,.9f}, {drift,.3f}, {cutoff,700}, {res,.2f}, {envAmt,1.5f}, {aA,.9f}, {aD,1}, {aS,.85f}, {aR,2}, {fA,1.5f}, {fD,2}, {fS,.6f},
        {lfoRate,.15f}, {lfoCut,.8f}, {master,.35f}, {choOn,1}, {choMix,.3f}, {revOn,1}, {revRt60,4}, {revMix,.35f}, {imgOn,1}, {imgWidth,1.3f} } },
    { "Supersaw Lead", { {uni,5}, {det,9}, {spread,.6f}, {fType,4}, {cutoff,1800}, {res,.3f}, {drive,1.3f}, {envAmt,2}, {aA,.005f}, {aD,.2f}, {aS,.8f}, {aR,.35f}, {fD,.35f}, {fS,.5f},
        {master,.4f}, {dlyOn,1}, {dlyMix,.2f}, {revOn,1}, {revRt60,1.8f}, {revMix,.2f} } },
    { "Sub Saw Bass", { {uni,1}, {drift,.05f}, {fType,4}, {cutoff,350}, {res,.15f}, {drive,1.2f}, {envAmt,2}, {keyTrack,.2f}, {aA,.003f}, {aD,.25f}, {aS,.8f}, {aR,.15f}, {fD,.25f}, {fS,.2f},
        {sub,.8f}, {master,.5f}, {satOn,1}, {satDrive,8}, {satMix,.6f} } },
    { "PWM Pluck", { {oWave,1}, {oPw,.35f}, {uni,3}, {det,8}, {spread,.5f}, {cutoff,700}, {res,.25f}, {envAmt,3.5f}, {keyTrack,.6f}, {aA,.001f}, {aD,.35f}, {aS,0}, {aR,.2f}, {fD,.25f}, {fS,0},
        {master,.5f}, {dlyOn,1}, {dlyTime,375}, {dlyMix,.2f}, {revOn,1}, {revRt60,1.4f}, {revMix,.18f} } },
  };
  return t;
}
inline void programValues(int idx, float* out) {
  defaultValues(out); const auto& ps = programs(); if (idx < 0 || idx >= (int)ps.size()) return;
  for (const auto& e : ps[idx].kv) out[e.i] = e.v;
}

// ---- Engine: SynthCore + FxChain with constant, host-reportable latency. ----
class Engine {
public:
  static constexpr int kLatency = Saturator::Latency;      // always reported; saturator-off path is delay-aligned (mix = 0)
  void prepare(double sr) { core.prepare(sr); fx.prepare(sr); float v[kNumParams]; defaultValues(v); setParams(v); }
  void reset() { core.allNotesOff(true); fx.reset(); }
  int latency() const { return kLatency; }
  // Call once per host block on the audio thread with the raw (real-unit) parameter values.
  void setParams(const float* v) {
    auto& p = core.p; auto I = [&](int k) { return (int)(v[k] + .5f); }; auto B = [&](int k) { return v[k] > .5f; };
    p.wave = (Wave)I(oWave); p.pulseWidth = v[oPw]; p.wave2 = (Wave)I(oWave2); p.osc2Level = v[oLevel2]; p.osc2Cents = v[oCents2];
    p.unison = I(uni); p.detuneCents = v[det]; p.stereoSpread = v[spread]; p.drift = v[drift]; p.subLevel = v[sub]; p.noiseLevel = v[noise];
    p.filter = (FilterType)I(fType); p.cutoffHz = v[cutoff]; p.resonance = v[res]; p.drive = v[drive]; p.envAmtOct = v[envAmt]; p.keyTrack = v[keyTrack];
    p.aA = v[aA]; p.aD = v[aD]; p.aS = v[aS]; p.aR = v[aR]; p.fA = v[fA]; p.fD = v[fD]; p.fS = v[fS]; p.fR = v[fR];
    p.lfoRate = v[lfoRate]; p.lfoCutOct = v[lfoCut];
    p.vibRateHz = v[vibRate]; p.vibCents = v[vibCents]; p.vibDelaySec = v[vibDelay]; p.vibFadeSec = v[vibFade]; p.atVibCents = v[atVib]; p.atCutOct = v[atCut];
    p.mono = B(mono); p.legato = B(legato); p.glideSec = v[glide]; p.bendRangeSemis = (float)I(bend); p.master = v[master];
    fx.sat.mode = I(satMode) == 1 ? Saturator::Tape : Saturator::Tube; fx.sat.driveDb = v[satDrive]; fx.sat.mix = B(satOn) ? v[satMix] : 0.f;   // off = dry, delay-aligned
    fx.satOn = true;
    fx.chorusOn = B(choOn); fx.chorus.rateHz = v[choRate]; fx.chorus.depthMs = v[choDepth]; fx.chorus.mix = v[choMix];
    fx.delayOn = B(dlyOn); fx.delay.timeMs = v[dlyTime]; fx.delay.feedback = v[dlyFb]; fx.delay.mix = v[dlyMix];
    fx.reverbOn = B(revOn); fx.reverb.rt60 = v[revRt60]; fx.reverb.hfDamp = v[revDamp]; fx.reverb.mix = v[revMix];
    fx.imagerOn = B(imgOn); fx.imager.width = v[imgWidth]; fx.outDb = v[outDb];
  }
  void noteOn(int n, float vel01) { core.noteOn(n, vel01); }
  void noteOff(int n) { core.noteOff(n); }
  void pitchBend(float n11) { core.setPitchBend(n11); }
  void sustain(bool on) { core.setSustain(on); }
  void pressure(float v01) { core.setAftertouch(v01); }
  void allNotesOff() { core.allNotesOff(false); }
  void allSoundOff() { core.allNotesOff(true); }
  void render(float* L, float* R, int n) { core.render(L, R, n); }                          // adds into L/R (caller clears)
  void finish(float* L, float* R, int n) { fx.process(L, R, n); SynthCore::finalize(L, R, n); }   // effects, then output limiter
  int activeVoices() const { return core.activeVoices(); }
  SynthCore core; FxChain fx;
};

} // namespace trance
