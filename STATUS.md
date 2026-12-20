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

## TRUE R&B bank (bank 8) - reference-driven, additive
Source: 3 demo videos + 2 images supplied (R_B_STUFF.rar). Audio extracted and measured over ~1,650 detected notes (data/rnb/refs.json): attack bimodal (plucks/keys 40-80 ms, pads 360-520 ms), median centroid ~230-650 Hz, slow-to-medium decays, Serum banks wide (L/R corr 0.2-0.3), synth-leads demo mostly mono-centred. The leads image is a preset LIST (Classic R&B Lead, Neo-Soul Lead, G-Funk Lead, West Coast, Funky Spectrum, Talk Box...), used to choose the 15 families.
Generator: web/rnb.js, 15 families x 1,000,000 ids = 15,000,000 IDS. Tested (tools/rnb_test.js): 0 invalid, deterministic, no duplicate names; ~58% of sampled ids are mutually distinct at 0.05 normalised parameter distance. IDS ARE NOT A COUNT OF AUDIBLY DISTINCT SOUNDS. Loads in headless Chromium via the real gen() path, no page errors.
NOT DONE / NOT TRUE: not auditioned; "100% exactly like the demos" is NOT achieved or measurable here (engine has no FM/EP model, no glide, no wavetables; Serum presets themselves were never available, only audio of them); descriptor ranges only, no per-preset matching; not in the VST3.

## Warm Soul Lead flagship + ATMOS bank (bank 9)
RNB family 16 'Warm Soul Lead' (appended, index 15; existing families/ids unchanged - distinctness test reproduces identical counts for 0-14). Seeds 0-9 are 10 authored sounds following the supplied spec mapped to engine units (A 35ms->a=.015, D 650ms->.2, S 82%, R 850ms->.2, LP ~3kHz->cut .75, vibrato 4-5Hz ~6-10 cents via pitch LFO, saw+triangle ~6 cents). Seeds >=10 are generic family variants, NOT hand-designed.
Gaps vs spec: engine has NO delayed vibrato onset, aftertouch/MPE, glide/legato portamento, additive/wavetable layer, saturation stage. Vibrato is immediate.
ATMOS (web/atmos.js): 10 departments x 1,000,000 ids = 10,000,000 IDS (Ambient Universe, Cinematic, Dreamscape, Emotional Melodies, Celestial, Organic Textures, Infinite Motion, Analog Dreams, Deep Space, Hybrid Layers). Uses existing FX (Parallax Well, Airglow, Texture Loom, S1GNAL B1OME, etc). Structural test: 0 invalid, ~81% of sampled ids distinct at 0.05 param distance. Granular/spectral/vector/physical-model engines are NOT implemented; 'Organic' and 'Hybrid' are 3-oscillator approximations. Not auditioned.

## C++ core update: Warm Soul Lead gaps closed + effects core (this update)
All numbers below were measured by tests in this repo (`tests/*.cpp`, JUCE-free, `g++ -O2 -std=c++17`). Nothing here has been auditioned by ear.
**SynthCore.h (additive; defaults neutral, existing dsp_tests + quality_audit still pass: 0 failures):**
second oscillator per unison voice (`wave2/osc2Level/osc2Cents`), per-voice vibrato with onset delay + fade-in (`vibRateHz/vibCents/vibDelaySec/vibFadeSec`),
channel aftertouch -> extra vibrato cents and cutoff (`setAftertouch`, `atVibCents`, `atCutOct`), mono voice mode with legato (no envelope retrigger),
portamento (`glideSec`, 99% time), note-stack fall-back to the previously held key. Controller smoothing/LFO now run on an absolute 16-sample grid, so output is identical for any host block size (tested 64 vs 480, 0.0 diff).
Not done: MPE (per-note pitch bend/slide/pressure), poly aftertouch, glide in poly mode, sustain pedal in mono mode.
**Fx.h (new):** 2x oversampler (31-tap half-band, latency 15 smp), tube/tape saturator (unity small-signal gain, parallel mix phase-aligned), chorus/ensemble (1-6 voices, wet high-passed 4-pole-ish so bass stays mono),
tape delay (wow/flutter, in-loop tone LP + saturation + DC block, feedback hard-capped at 0.92), 8-line Hadamard FDN reverb (pre-delay, HF damping, modulation), M/S imager (side high-passed 4th order = mono bass), serial `FxChain` with bit-exact bypass.
Measured (tests/fx_tests.cpp, 19 checks): oversampling cuts tube alias energy -21.2 -> -39.4 dB at 24 dB drive; reverb RT60 set 1/2.5/5 s -> measured 0.83/2.07/4.15 s (about 17% short, consistent; not yet calibrated);
tape-delay first echo within 0.1 ms of setting; all effects bounded at extreme parameters (30 s RT60, feedback request 9.0, width 2); 80 Hz stays mono through chorus (L/R corr > .97) and imager (side -25 dB or better); full chain ~2.3% of one core at 48 kHz.
Not done: shimmer/convolution/spring/cathedral reverbs, granular/spectral FX, harmonic exciter, multiband EQ/compression, transient shaper, phaser/flanger/rotary, effect routing matrix, intelligent effect assignment, intensity levels, A/B. None of these are in the VST3 yet; Plugin.cpp is still the 35-line skeleton and this core has never been compiled against JUCE.
**Warm Soul Lead (C++ patch in tests/lead_tests.cpp):** saw + triangle (+6 ct), 2 unison, LP 2.6 kHz, A 35 ms / D 650 ms / S 82% / R 850 ms, 4.8 Hz vibrato 9 ct delayed 450 ms, aftertouch, legato + 60 ms glide.
Verified numerically: vibrato deviation 0.01 ct before the delay vs 17.5 ct after (set 20, 60 ms measurement window), aftertouch 0 -> 17.3 ct, legato level change -0.04 dB, glide pitch path, fall-back note. Demo WAVs (dry / processed, loudness-matched, same phrase) rendered; processed gain -1.15 dB to match RMS.
Still a single patch, not ten distinct variations in C++; the browser bank still has the older Warm Soul Lead seeds without delayed vibrato/glide/saturation.
**data/universe/taxonomy.json:** three-axis classification (48 sound-design worlds x 26 instrument identities x 33 characters). Status per world measured against this repo: 5 partial, 43 planned. No preset is tagged with it yet.
Build/run: `g++ -O2 -std=c++17 tests/fx_tests.cpp -o fx_tests && ./fx_tests` (same for lead_tests, dsp_tests, quality_audit).

## Reference material added (docs only, nothing executed)
`docs/knowledge/` (17 files), `data/rnb_reference/` (TRUE R&B master reference), `docs/README.md` (index + briefs list), `data/dna/warm_soul_lead.dna.json` (first Sound DNA record, status "rendered", listening "not-auditioned").
The two new briefs (Hybrid Sound Fusion + Sound DNA; Universal Sound Design Intelligence System) are NOT implemented. Fusion engine, DNA-driven generator, SPACE intensity levels (Touch/Depth/Bloom/Infinite) and formant/vocal engine do not exist yet; only the DNA schema file and the reference docs were added.

## v0.2: plugin wired to the real engine (this update)
**Merge:** this tree = `trance-latest_1.zip` (web/, tools/, CMake, banks, golden manifest) + `trance-core-update.zip` (newer C++ DSP, Fx.h, lead/fx tests, docs/, data/dna|rnb_reference|universe).
`web/rnb.js` and `web/atmos.js` (banks 8/9 described above) were in NEITHER upload, so those two banks are absent from this tree; `trance-preview.html` has the older bank set.
**New:** `Source/PluginEngine.h` (JUCE-free): 57-parameter table, 6 factory programs (built from the reference patches; not auditioned), `Engine` = SynthCore + FxChain with constant 15-sample latency (saturator off = delay-aligned dry).
`Source/Plugin.cpp` rewritten: APVTS parameters, MIDI (note/bend/sustain/channel pressure/all-notes-off, sample-accurate split), programs, XML state save/restore, 8 s tail, generic editor.
CMake: VST3 + Standalone, optional JUCE-free test targets. CI: new `dsp-tests` job (all tests + golden check + validators) alongside the Windows build.
**Bugs found by the new tests and fixed (both were host-block-size dependence, i.e. non-reproducible renders):**
1. `TapeDelay` wow-noise counter restarted every host block. Now a running counter.
2. `SynthCore`: filter control tick and bend/aftertouch smoothers were chunk-relative; now on the absolute 16-sample grid. Output is bit-identical for block sizes 16/64/480/1023 and within 1e-5 (-98 dB) for 37 on the pad program with reverb. (Earlier tests only used multiples of 16.)
**Tests (all JUCE-free, run here): dsp_tests, fx_tests, lead_tests, quality_audit (48 renders), engine_tests (new, 15 checks):** param-table validity; every parameter at min and at max (228 renders, 2 sample rates, block 37) finite and <= 1.0; all params at min / all at max;
each program in range and audible; constant latency (impulse at 10 -> 25 with saturation on and off); block-size independence with all FX on; CPU (8 voices x 7 unison + full FX = 7.8% of one core, 48 kHz, this sandbox).
Golden preset check: OK (198 categories unchanged). PALACE/Trinity validators pass (parameter checks only).
**Not done / not true yet:** never compiled against JUCE; no custom editor; no sample playback, wavetable/FM/additive/granular/physical/modal/spectral engines, mod matrix or layers; Presets.h/web banks not ported (no PresetV2, no Original/Enhanced in the plugin);
parameter changes are per-block (no per-sample smoothing); no oversampled filter drive; never auditioned by ear; VST2 / FL Studio 11 / Windows 7-8 untested or unsupported.
