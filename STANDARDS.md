# TRANCE sound-design and preservation standards (binding for all work)
Condensed from the "Original Preset Preservation & Flagship Sound Enhancement" and "Universal Flagship Sound Design" directives.

## Preservation (never negotiable)
1. Original presets, categories, families, ids, names and recipes are never removed, renamed, merged or re-seeded. `tools/preset_golden --check tools/PRESET_GOLDEN.tsv` must print OK after every change.
2. Upgrades are additive: Original and Enhanced coexist for the same id (Enhanced tick box); new banks (PALACE, Trinity) get new ids and never reuse old ones.
3. PALACE recipes and ids are never altered. Trinity authored data lives untouched in `data/trinity/`; `Source/TrinityPresets.h` is kept as delivered.
4. Back up before changing; every change must be reversible.

## Quality (every preset, every bank)
Rich but controlled harmonics, balanced spectrum, clear identity and category purpose, intentional movement (not constant wobble), correct gain staging (no clipping, no DC), mono compatibility, musical response to velocity/mod wheel/pitch bend, effects that support (not replace) the sound. Loudness-match before comparing Original vs Enhanced. No padding the library with renamed near-duplicates.

## Certification classes (the only labels allowed)
- FLAGSHIP CERTIFIED: implemented, tested, AUDITIONED by a person, meets the standard.
- NEEDS IMPROVEMENT: known problem.
- NOT YET VERIFIED: generated recipe or untested.
Current ledger: FLAGSHIP CERTIFIED = 0. Everything else is NOT YET VERIFIED. No preset has been auditioned by a person. Automated checks here are structural/range tests and a few measured peak levels; they are not proof of musical quality.

## Process
Inspect -> implement in the real engine -> render/measure -> audition -> fix -> re-test -> report what was and was not tested. Never describe a feature as done unless it compiled, ran and was tested.
