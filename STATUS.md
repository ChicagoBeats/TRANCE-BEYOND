# TRANCE implementation status (honest)

## Phase 1 audit (from the actual source)
| Area | State |
|---|---|
| Native VST3 (`Source/Plugin.cpp`, 35 lines) | Skeleton: 1 naive saw, 16 voices, fixed ADSR, generic editor, no params, no state, no tail. |
| `Source/Presets.h` | Not compiled. 190 families x 500k = 95M ids by the code, README/comments say 13M. Recipes, not stored presets. |
| Browser prototype (`web/*.js`, `trance-preview.html`) | Real Web Audio synth: 3 osc, 4 filter types, 1 LFO, unison, 20 effects, arp/seq, samples. 5 UIs. |
| PALACE (110,000) | Recipes in JS; "passed" = parameter-range checks, no audio rendered (per PALACE_PLAN.md). |
| Engines 2-6, layers, mod matrix, ENV2-4, LFO2-4 | Not implemented anywhere (labels / orange proto dots). |
| Windows 7/8, FL11 | Untested. VST3-only; FL Studio 11 is VST2-era. JUCE 6.1.6 pinned. |

## Phase 2 (started): JUCE-free DSP core in `Source/dsp/`
Built and tested with `g++ -O2 -std=c++17 tests/dsp_tests.cpp` (no JUCE needed).
Implemented: polyBLEP saw/pulse(PWM)/triangle/sine, unison + stereo spread + drift, TPT SVF (LP/HP/BP/Notch), tanh ladder, exponential ADSR (amp+filter),
32-voice pool, 4 ms click-free voice stealing, sustain pedal, smoothed pitch bend, DC blocker, velocity.
Measured (this sandbox, one core, 48 kHz): see tests output. 16 voices x 7 unison: SVF ~11% core, ladder ~27% core.
Known limits: 2nd-order polyBLEP leaves ~-28 dB inharmonic energy at C7; hard sync, FM/AM, noise, sub-osc not done;
filter drive is not oversampled (ECO/STANDARD/PRO/ULTRA modes NOT implemented); not yet wired into JUCE; never compiled against JUCE; never listened to.

## Universal quality gate (`tests/quality_audit.cpp`)
Objective per-category checks over 4 octaves x 3 velocities: finite, peak <= 1.0 after output limiter, DC, RMS window, single-oscillator aliasing (< -22 dB),
velocity response (3..20 dB), octave loudness spread (< 9 dB). Bass: >50% energy < 250 Hz + mono-compatible. Lead: presence above 1.5 kHz. Pad: stereo width in 0.2..0.97
and spectral movement > 8% over 12 s. Pluck: peak < 30 ms, >12 dB decay by 1 s.
Status: 48 renders, 0 failures on 4 reference patches (Pad, Lead, Bass, Pluck). These metrics detect defects; they do not prove a sound is good. No human listening yet.
Engine additions: sub oscillator, noise, shared LFO -> cutoff, output soft-limiter `SynthCore::finalize`.
Not yet done: oversampled nonlinear stages, wavetable/FM/additive/granular/physical engines, effects, reference-audio analysis, any preset (the 4 patches are tests, not factory presets).

## Original banks: Enhanced toggle (preview only)
All original banks (Zensphere, Tranquillity, Space, Fantasy x Tranq, Fantasy original recipes) are intact. PALACE is untouched.
New `Enhanced` checkbox next to the seed box (default ON) applies a deterministic, role-based upgrade (pad / bass / lead / pluck) to the same preset id:
more unison + detune, sub, gentle chorus, role-appropriate reverb, bass kept tight/mono-ish, resonance capped. Untick it to hear the untouched original.
Status: script syntax-checked only. NOT yet auditioned or run in a browser by me. The C++ plugin does not have this yet.

## Nexus BROWSER now reaches the whole library (preview)
Cause of "missing presets": Nexus BROWSER was hard-coded to 9 categories x 10 names (+User) and never listed the other banks.
Fix (web/ifs1.js, additive): below the original 10 categories it now lists ORIGINAL FANTASY (198 cats), ZENSPHERE (240), TRANQUILLITY (240), SPACE (240), PALACE (120),
each with paged lists (100 per page, Prev/Next, type a number in Search to jump). Original quick categories are unchanged.
Tested in headless Chromium: 1,053 category rows, clicking Fantasy/PALACE/Zensphere presets loads them, no page errors. Not tested by ear.

## Trinity bank (new, additive) - bank 6 in the preview
Source: `data/trinity/` (500 authored sounds in 20 departments + 109 character modifiers, unchanged) and `Source/TrinityPresets.h` (kept as delivered, NOT used: its 32 columns are for another engine, "TRUE MAGIC", and are undocumented; the JSON is the source of truth).
`tools/build_trinity.py` -> `web/trinity.js`. Seeds 0-24 of each department = the 25 authored originals. Seeds >= 25 = deterministic variants: base sound + 1-5 modifiers, with a minimum-difference gate (0.075, same metric as data/trinity/validate.py).
Addressable ids: 20 departments x 5,398,250 = 107,965,000. THAT IS AN ID COUNT, NOT A COUNT OF DISTINCT SOUNDS. Measured (tools/trinity_test.js): greedy packing at the 0.075 threshold gives about 90-160 mutually distinct variants per base, so roughly 50-80k structurally distinct sounds in total; ~16% of variants still land within 0.075 of their base.
Engine mapping gaps (flagged per preset in `P.tri.approx`): noise oscillator -> saw at half level, organ -> sine + octave sine, negative filter-envelope amount -> 0, filter envelope timings share the amp envelope, velocity/pan/filter-env times not mapped. Added exact per-oscillator tuning (`o.cents`, default 0, so no existing preset changes).
Tested: structural test (60,000 variants, 0 invalid), real-Chromium load + audio peak/RMS on authored sounds from 6 departments (peaks 0.05-0.54, no clipping; loudness is NOT normalised across presets), Nexus browser lists/pages/loads Trinity. Not tested by ear. C++ plugin does not have Trinity yet.

## Beautiful bank (bank 7) + engine upgrades - reference-driven sound design
Reference set: 9 WAV samples you supplied (8 chord/pad sounds + 1 snare). Measured, not auditioned (data/references/refs.json). Common traits: very dark/warm spectrum (centroid 240-1400 Hz, tilt -5..-17 dB/oct), very wide stereo (L/R corr 0.19-0.45, side -1.7..-4.8 dB, wide even below 150 Hz), slow natural decay (-20 dB at 2.5-10 s), slow movement (AM depth 8-32%, centroid variation 3-29%), RMS -20..-31 dBFS.
Engine additions (additive; defaults off so no existing preset changes): `P.sp` true unison stereo spread (dual filter paths L/R; with sp=1 corr 0.99 -> ~0), `P.chord` chord memory (verified: [0,4,7,11] plays C,E,G,B).
Generator: web/beautiful.js, 6 families x 500,000 ids (3,000,000 ids), parameter ranges taken from the measurements.
Closed-loop test through the real engine (tools/reference/*): tuned seeds 114/120 = 95% of descriptor measurements inside the reference range (+15% tolerance); UNTUNED holdout seeds 113/120 = 94%.
Known issues: decay is shorter than the shortest reference in 5 of 12 holdout renders; AM depth too high in 2; low band is as wide as the references (mono-compat risk); no drum/snare synthesis in the engine so the snare reference is not reproduced; descriptor match is NOT proof it sounds like the references; ids are not distinct sounds (distinctness of this bank not yet measured); not auditioned; not in the VST3.
