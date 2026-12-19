# PALACE integration plan (Stage 1) and status

## What the existing project actually is (inspected)
- `Source/Plugin.cpp` (JUCE 6.1.6 VST3): a 35-line skeleton. One saw oscillator, ADSR, 16 voices, generic editor, no presets, no state saving.
- `trance-preview.html` + `web/*.js`: the real synth so far, a Web Audio prototype. 3 oscillators, filter, 4 envelope-style controls, 1 LFO, unison, 20 effects, arpeggiator, sequencer, sample loading.
- Presets are **deterministic recipes** (seed -> parameter set), not stored files. Banks: Zensphere, Tranquillity, Space, Fantasy.
- There is no wavetable/FM/granular/physical/spectral engine as separate DSP. "Engines" are oscillator-waveform recipes (`ENG` table) plus effects.

PALACE is therefore built the same way: a new bank (`PALACE`, value 5) in that recipe system. Nothing existing was removed.

## What was added
- `web/palace.js`: 120 families (20 core x 500 + 100 expansion x 1000 = 110,000 recipes), vocabulary/metadata, lazy per-family metadata cache, search, validator, browser panel (PALACE button, bottom right).
- Hooks in `trance-preview.html`: bank option 5, `fillCat` lists PALACE families, `gen()` loads a PALACE preset.
- `tools/palace_validate.js` -> `PALACE_REPORT.md/json`.
- `tools/assemble.py` now injects `palace.js`.

## Honest mapping of the spec onto what exists
| Spec | Status |
|---|---|
| 110,000 presets, 120 families, unique names | Done as recipes. 0 duplicate names, 0 duplicate parameter sets. |
| "Original, individually designed" | Not literally. Each family has a hand-set range profile; presets inside a family are stratified (Halton) + seeded variations of it. The 100 expansion families are 10 architectures x 10 palettes, not 100 hand-built designs. |
| Sound-character metadata + search | Done: freq/texture/movement/space/emotion masks, engine label, instrument, core/expansion, favorites. |
| 8 engines | **Not built.** `Engine` is a label; the sound comes from the existing oscillators + filter + effects. Real wavetable, FM, granular, sample, physical, additive DSP are new engineering. |
| Sample-based instruments (piano, strings, harp, flute) | **No samples exist.** Those families are synthesized approximations. 0 presets reference samples. |
| 25 effects | Existing 20 cover roughly: EQ, MBComp, saturation (Distortion), Chorus, Phaser, Flanger, AutoPan, TapeEcho, Delay, Reverb (generated IR), granular reverb (Parallax Well), glow/shimmer-like (Airglow). **Missing:** multi-tap delay, reverse reverb, spectral effects, transient shaper, true ensemble, stereo widener, real multiband EQ. |
| Modulation (step seq, followers, aftertouch, macros) | Only the existing LFO/macros. Not extended. |
| Browser: previous/next, preview, favorites, filters | Done. User folders / user preset saving: use the existing Library "My presets"; PALACE-specific folders not built. |
| Fast with 110k | Metadata built lazily per family (<= 1000 presets), filtered search measured ~0.5 ms warm, first scan of all families ~3 s headless. |
| JUCE plugin | **Unchanged.** PALACE is not in the VST3 yet. Porting is a separate stage. |

## Production counter (from `PALACE_REPORT.md`)
Designed 110,000 / implemented 110,000 / passed parameter checks 110,000 / failed 0 / need assets 0 / remaining 0.
"Passed" = parameter ranges valid and audibility guard (oscillator level, filter not closed, note sustains or rings). **No audio was rendered and the UI was not run in a browser in this session.**

## Next stages (not started)
1. Open `trance-preview.html` in Chrome, audition families, tune the family profiles by ear.
2. Add missing effects (multi-tap, reverse, transient, stereo widener) to the web engine.
3. Real engines (FM operators, wavetable scan, grain player) where the oscillator recipes aren't enough.
4. Port the PALACE generator to C++ in `Source/` (Presets.h pattern) after the plugin has presets/state.
