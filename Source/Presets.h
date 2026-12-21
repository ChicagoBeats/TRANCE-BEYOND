// JUCE-free parameter table + factory presets + parameter->engine mapping.
// Single source of truth: the plugin AND tools/preset_test.cpp both use this file,
// so the test exercises exactly what the plugin runs.
#pragma once
#include "TranceEngine.h"
#include <vector>
#include <cmath>
#include <algorithm>

namespace tr
{
enum ParamKind { kFloat, kInt, kChoice, kBool };

// Order matters: it is the order parameters are registered with the host.
enum ParamIndex { pVol, pAtk, pDec, pSus, pRel, pF1Cut, pF1Res, pF1Drive, pF1Env, pF2Cut, pF2Res,
                  pFine, pDetune, pSpread, pLfoRate, pLfoDepth, pUnison, pSubOct, pWave, pQuality,
                  pSubOn, pF1On, pF2On, pReverb,
                  pChMix, pChRate, pChWidth, pPhMix, pPhFreq, pPhFeed, pDlyMix, pDlyTime, pDlyFeed, pRvSize, pRvWidth, pPan,
                  pChOn, pPhOn, pDlyOn, pRvOn,
                  pDist, pCrush, pRing, pTrem, pAutoPan, pFlange,
                  // performance settings: presets never change these
                  pArpOn, pArpHold, pArpRate, pArpPat, pArpOct, pArpGate, pBpm, pSeqOn, pMono, pGlide, pPoly,
                  // blend: sampler + macro field (presets never change these either)
                  pSmpMix, pSmpTune, pSmpLoop, pMacroOn, pFieldX, pFieldY, pWander, kNumParams };

struct ParamSpec { const char* id; const char* name; ParamKind kind; float lo, hi, def, skew; };

inline constexpr ParamSpec kSpecs[kNumParams] = {
    { "vol",     "Volume",             kFloat,  0.f,     1.f,     0.7f,    1.f   },
    { "atk",     "Attack",             kFloat,  0.001f,  8.f,     0.01f,   0.35f },
    { "dec",     "Decay",              kFloat,  0.001f,  8.f,     0.4f,    0.35f },
    { "sus",     "Sustain",            kFloat,  0.f,     1.f,     0.7f,    1.f   },
    { "rel",     "Release",            kFloat,  0.001f,  8.f,     0.4f,    0.35f },
    { "f1cut",   "Filter 1 Cutoff",    kFloat,  20.f,    20000.f, 9000.f,  0.3f  },
    { "f1res",   "Filter 1 Resonance", kFloat,  0.f,     1.f,     0.2f,    1.f   },
    { "f1drive", "Filter 1 Drive",     kFloat,  0.f,     1.f,     0.f,     1.f   },
    { "f1env",   "Filter 1 Env Mod",   kFloat, -1.f,     1.f,     0.3f,    1.f   },
    { "f2cut",   "Filter 2 Cutoff",    kFloat,  20.f,    20000.f, 18000.f, 0.3f  },
    { "f2res",   "Filter 2 Resonance", kFloat,  0.f,     1.f,     0.1f,    1.f   },
    { "fine",    "Fine Tune",          kFloat, -100.f,   100.f,   0.f,     1.f   },
    { "detune",  "Unison Detune",      kFloat,  0.f,     1.f,     0.25f,   1.f   },
    { "spread",  "Unison Spread",      kFloat,  0.f,     1.f,     0.5f,    1.f   },
    { "lfoRate", "LFO Rate",           kFloat,  0.05f,   20.f,    0.5f,    0.4f  },
    { "lfoDepth","LFO Depth",          kFloat,  0.f,     1.f,     0.f,     1.f   },
    { "unison",  "Unison Voices",      kInt,    1.f,     8.f,     3.f,     1.f   },
    { "subOct",  "Sub Octave",         kInt,   -2.f,     0.f,    -1.f,     1.f   },
    { "wave",    "Oscillator Wave",    kChoice, 0.f,     3.f,     0.f,     1.f   },
    { "quality", "Quality",            kChoice, 0.f,     3.f,     1.f,     1.f   },
    { "subOn",   "Sub On",             kBool,   0.f,     1.f,     1.f,     1.f   },
    { "f1On",    "Filter 1 On",        kBool,   0.f,     1.f,     1.f,     1.f   },
    { "f2On",    "Filter 2 On",        kBool,   0.f,     1.f,     0.f,     1.f   },
    { "reverb",  "Reverb",             kFloat,  0.f,     1.f,     0.16f,   1.f   },
    { "chMix", "chMix", kFloat, 0.00f, 1.00f, 0.00f, 1.f },
    { "chRate", "chRate", kFloat, 0.05f, 6.00f, 0.80f, 1.f },
    { "chWidth", "chWidth", kFloat, 0.00f, 1.00f, 0.50f, 1.f },
    { "phMix", "phMix", kFloat, 0.00f, 1.00f, 0.00f, 1.f },
    { "phFreq", "phFreq", kFloat, 100.00f, 4000.00f, 800.00f, 1.f },
    { "phFeed", "phFeed", kFloat, 0.00f, 0.85f, 0.30f, 1.f },
    { "dlyMix", "dlyMix", kFloat, 0.00f, 1.00f, 0.00f, 1.f },
    { "dlyTime", "dlyTime", kFloat, 0.05f, 1.50f, 0.35f, 1.f },
    { "dlyFeed", "dlyFeed", kFloat, 0.00f, 0.90f, 0.35f, 1.f },
    { "rvSize", "rvSize", kFloat, 0.00f, 1.00f, 0.60f, 1.f },
    { "rvWidth", "rvWidth", kFloat, 0.00f, 1.00f, 1.00f, 1.f },
    { "pan", "pan", kFloat, -1.00f, 1.00f, 0.00f, 1.f },
    { "chOn", "chOn", kBool, 0.f, 1.f, 1.f, 1.f },
    { "phOn", "phOn", kBool, 0.f, 1.f, 1.f, 1.f },
    { "dlyOn", "dlyOn", kBool, 0.f, 1.f, 1.f, 1.f },
    { "rvOn", "rvOn", kBool, 0.f, 1.f, 1.f, 1.f },
    { "dist", "Distortion", kFloat, 0.f, 1.f, 0.f, 1.f },
    { "crush", "Bitcrusher", kFloat, 0.f, 1.f, 0.f, 1.f },
    { "ring", "Ring Mod", kFloat, 0.f, 1.f, 0.f, 1.f },
    { "trem", "Tremolo", kFloat, 0.f, 1.f, 0.f, 1.f },
    { "autoPan", "Auto Pan", kFloat, 0.f, 1.f, 0.f, 1.f },
    { "flange", "Flanger", kFloat, 0.f, 1.f, 0.f, 1.f },
    { "arpOn", "Arp On", kBool, 0.0f, 1.0f, 0.0f, 1.f },
    { "arpHold", "Arp Hold", kBool, 0.0f, 1.0f, 0.0f, 1.f },
    { "arpRate", "Arp Rate", kInt, 0.0f, 3.0f, 2.0f, 1.f },
    { "arpPat", "Arp Pattern", kInt, 0.0f, 4.0f, 0.0f, 1.f },
    { "arpOct", "Arp Octaves", kInt, 1.0f, 3.0f, 1.0f, 1.f },
    { "arpGate", "Arp Gate", kFloat, 0.1f, 1.0f, 0.6f, 1.f },
    { "bpm", "Tempo", kFloat, 40.0f, 220.0f, 120.0f, 1.f },
    { "seqOn", "Sequencer Run", kBool, 0.0f, 1.0f, 0.0f, 1.f },
    { "mono", "Mono Mode", kInt, 0.0f, 2.0f, 0.0f, 1.f },
    { "glide", "Glide", kFloat, 0.0f, 1.0f, 0.0f, 1.f },
    { "poly", "Polyphony", kInt, 1.0f, 32.0f, 32.0f, 1.f },
    { "smpMix", "Sample Blend", kFloat, 0.f, 1.f, 0.f, 1.f },
    { "smpTune", "Sample Pitch", kFloat, -12.f, 12.f, 0.f, 1.f },
    { "smpLoop", "Sample Loop", kBool, 0.f, 1.f, 0.f, 1.f },
    { "macroOn", "Macro Field On", kBool, 0.f, 1.f, 0.f, 1.f },
    { "fieldX", "Field X", kFloat, 0.f, 1.f, 0.5f, 1.f },
    { "fieldY", "Field Y", kFloat, 0.f, 1.f, 0.5f, 1.f },
    { "wander", "Field Wander", kBool, 0.f, 1.f, 0.f, 1.f },
};

inline float clampParam (int i, float v)
{
    const auto& s = kSpecs[i];
    if (! std::isfinite (v)) return s.def;
    return std::min (std::max (v, s.lo), s.hi);
}

// raw = kNumParams plain (un-normalised) values in ParamIndex order.
inline Params makeParams (const float* raw)
{
    float v[kNumParams];
    for (int i = 0; i < kNumParams; ++i) v[i] = clampParam (i, raw[i]);
    Params p;
    p.vol = v[pVol]; p.atk = v[pAtk]; p.dec = v[pDec]; p.sus = v[pSus]; p.rel = v[pRel];
    p.f1cut = v[pF1Cut]; p.f1res = v[pF1Res]; p.f1drive = v[pF1Drive]; p.f1env = v[pF1Env];
    p.f2cut = v[pF2Cut]; p.f2res = v[pF2Res];
    p.fine = v[pFine]; p.detune = v[pDetune]; p.spread = v[pSpread];
    p.lfoRate = v[pLfoRate]; p.lfoDepth = v[pLfoDepth];
    p.unison = (int) std::lround (v[pUnison]);
    p.wave   = (int) std::lround (v[pWave]);
    p.subOct = (int) std::lround (v[pSubOct]);
    p.mono = (int) std::lround (v[pMono]); p.poly = (int) std::lround (v[pPoly]); p.glide = v[pGlide];
    p.subOn = v[pSubOn] > 0.5f; p.f1On = v[pF1On] > 0.5f; p.f2On = v[pF2On] > 0.5f;
    p.sampleMix = v[pSmpMix]; p.sampleTune = v[pSmpTune]; p.sampleLoop = v[pSmpLoop] > 0.5f;
    return p;
}
inline Quality makeQuality (const float* raw) { return qualityFor ((int) std::lround (clampParam (pQuality, raw[pQuality]))); }

struct PresetValue { int param; float v; };
struct Preset { const char* name; std::vector<PresetValue> v; };

inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p = {
        { "Tranquility", { {pWave,0},{pUnison,4},{pDetune,0.3f},{pSpread,0.8f},{pAtk,1.6f},{pDec,4.2f},{pSus,0.6f},{pRel,3.f},{pF1Cut,1450.f},{pF1Res,0.31f},{pF1Env,0.2f},{pVol,0.6f} } },
        { "Glass Pad",   { {pWave,2},{pUnison,6},{pDetune,0.35f},{pSpread,1.f},{pAtk,0.8f},{pDec,2.f},{pSus,0.7f},{pRel,2.5f},{pF1Cut,5000.f},{pF1Res,0.15f},{pF1Env,0.1f} } },
        { "Trance Lead", { {pWave,0},{pUnison,7},{pDetune,0.45f},{pSpread,0.7f},{pAtk,0.005f},{pDec,0.3f},{pSus,0.8f},{pRel,0.25f},{pF1Cut,7000.f},{pF1Res,0.3f},{pF1Env,0.4f} } },
        { "Sub Bass",    { {pWave,3},{pUnison,1},{pDetune,0.f},{pSpread,0.f},{pAtk,0.003f},{pDec,0.4f},{pSus,0.9f},{pRel,0.15f},{pF1Cut,900.f},{pF1Res,0.1f},{pF1Env,0.1f},{pSubOn,1},{pSubOct,-1} } },
        { "Soft Keys",   { {pWave,2},{pUnison,2},{pDetune,0.1f},{pSpread,0.4f},{pAtk,0.004f},{pDec,1.2f},{pSus,0.25f},{pRel,0.6f},{pF1Cut,3500.f},{pF1Res,0.1f},{pF1Env,0.5f} } },
        { "Wide Saw",    { {pWave,0},{pUnison,8},{pDetune,0.6f},{pSpread,1.f},{pAtk,0.02f},{pDec,0.6f},{pSus,0.7f},{pRel,0.5f},{pF1Cut,4500.f},{pF1Res,0.2f},{pF1Env,0.3f} } },
        { "Dream Bells", { {pWave,3},{pUnison,3},{pDetune,0.2f},{pSpread,0.9f},{pAtk,0.002f},{pDec,2.5f},{pSus,0.f},{pRel,2.f},{pF1Cut,12000.f},{pF1Res,0.05f},{pF1Env,0.f} } },
        { "Hollow Pluck",{ {pWave,1},{pUnison,3},{pDetune,0.15f},{pSpread,0.5f},{pAtk,0.002f},{pDec,0.35f},{pSus,0.f},{pRel,0.3f},{pF1Cut,2500.f},{pF1Res,0.4f},{pF1Env,0.8f} } },
    };
    return p;
}

// Every parameter's target value for a preset: unlisted parameters fall back to their default,
// so every preset is fully defined. Out-of-range values are clamped. Quality is left to the caller.
inline void presetTargets (const Preset& pr, float* out)
{
    for (int i = 0; i < kNumParams; ++i) out[i] = kSpecs[i].def;
    for (const auto& pv : pr.v)
        if (pv.param >= 0 && pv.param < kNumParams) out[pv.param] = clampParam (pv.param, pv.v);
}
} // namespace tr
