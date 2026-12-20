# TRANCE preset library: audit and preservation baseline (measured, not assumed)

Source examined: trance-preview.html, web/*.js, Source/Presets.h, Source/dsp/*, tests/*, docs. **The zip contains no git history**, so
"what was removed" cannot be proven from history; the baseline below is what the files contain today. Keep your GitHub history as the authority.

## Architecture (as it actually is)
Presets are deterministic recipes, not stored files: `gen(id)` -> seeded RNG -> Preset struct. Nothing is ever loaded into RAM.
- 8 classic categories: id = c + 8k.
- 190 families (Fam table), 500,000 presets each: id = 100,000,000 + family*500,000 + k. Family table is IDENTICAL in HTML (line 147) and C++ (0 differing rows).
- PALACE bank (web/palace.js): 120 families, 110,000 recipes. JS only, separate system.

## Counts
| Quantity | Value |
|---|---|
| Categories reachable (8 classic + 190 families) | 198 (`numCats()`) |
| Family ids | 190 x 500,000 = 95,000,000 |
| Classic ids | 8 x 500,000 intended (= 4,000,000); id space allows 12.5M each |
| README / comment claim | "8 classic + 18 families x 500k = 13,000,000" (26 x 500k) |
| Current intended capacity | 8x500k + 190x500k = 99,000,000, plus PALACE 110,000 |
| Distinct param sets in 380,000-id family sample | 380,000 (no parameter duplicates) |
| Distinct param sets in 160,000 classic ids | 160,000 |

So 13M is the original headline (26 x 500k); the code has since grown to 198 categories. The first 18 families keep indices 0-17, which the seed
depends on (`fi*500000`), so they generate the same values as before IF the table order was never changed: unverifiable without history.

## Defects found (nothing changed yet; listed for your decision)
1. **Name collision**: families "Warm Tones" and "Warm Tine Keys" share prefix "Mellow" -> 500,000 duplicate display names (id differs, sound differs). Fix additively (display disambiguation), never by changing ids.
2. **Classic id overrun**: classic id = c+8k collides with the family id space at k >= 12.5M. Harmless while k < 500,000; enforce the bound.
3. **Not "valid, playable" by ear**: no preset has ever been rendered through audio. The 13M and 110k "passed" figures are parameter-range checks only.
4. **Engine labels**: Fam.eng values 0-17 (11-17 are mapped to 0 by `f.eng>10?0:f.eng`). The HTML ENG table has 10 oscillator recipes. These are oscillator-wave recipes, not the six engines in your spec. 0 presets use samples.
5. **Preset struct (20 fields) drives only** wave/oct/filter/ADSR/spread/reverb. It does not reach the new C++ core yet: `Plugin.cpp` is still the 35-line skeleton and `Presets.h` is not in CMake.
6. Delivery: the zip holds a duplicate nested tree `trance/trance/`. The nested one is newer (SynthCore with sub/noise/LFO/limiter, tests/quality_audit.cpp). Use it as the base.

## Verified in this session
- `tests/dsp_tests.cpp`: 12/12 pass. `tests/quality_audit.cpp`: 48 renders, 0 failures (4 reference patches, objective metrics only).
- `node tools/palace_validate.js`: 110,000 pass, 0 failures (parameter checks only).
- CMake/JUCE: **not compiled** (no cmake or JUCE in this sandbox). Windows 7/8 and FL Studio 11: untested.
- Observed: 100 simultaneous notes peak 2.62 before the output limiter; the limiter bounds it, but gain staging needs work.

## Compatibility lock added
`tools/preset_golden.cpp` + `tools/PRESET_GOLDEN.tsv` hash `gen()` and `nameOf()` for all 198 categories x 4,096 sampled indices.
`preset_golden --check tools/PRESET_GOLDEN.tsv` must print OK after every future change. Any edit that alters an original preset fails it.
This proves the CURRENT generator is frozen; it cannot prove it equals your earlier version.

## Restoration scorecard (what can honestly be said now)
| Item | Original (claimed) | Current (verified) |
|---|---|---|
| Categories | 26 (8+18) | 198 |
| Families | 18 | 190 (+120 PALACE) |
| Capacity | 13,000,000 | 99,000,000 + 110,000 |
| ID/recipe compatibility | n/a | frozen by golden manifest from now on |
| Original presets preserved | unverifiable w/o history | 0 deleted in files provided |
| Upgraded presets | 0 | 0 |
| New variations | 0 | 0 |
| Missing/incompatible | | engines 2-6, layers, mod matrix, effects rack in C++, preset->engine converter, state save, any audition |

## Proposed additive plan
1. Port `Presets.h` into the plugin unchanged; add `PresetV2` (layers, mod slots, fx chain, engine id) and `convert(Preset)->PresetV2` so every original id loads.
2. Store only: id + enhancementVersion + optional override delta. Original / Upgraded / Variation selectable per id; compare = A/B of the same id.
3. Enhancement = pure function (id, version) -> PresetV2 (deterministic), by category strategy, using only engines that exist and pass tests.
4. Batch/checkpoint tool renders each preset headless through SynthCore (metrics from quality_audit) and flags the ones needing listening.
Build the engine features first (they gate step 3); do not process the library before a representative sample passes.
