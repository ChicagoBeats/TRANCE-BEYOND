# 00 — Master Index and Operating Model

## Mission

Build a durable, expandable sound-design knowledge system that supports everything from a single expressive lead to large instrument families, hybrid synthesis engines, cinematic atmospheres, and full preset libraries.

## Core model

The system has five connected layers:

1. **Intent:** What should the sound do musically and emotionally?
2. **Source construction:** Which instrument model and synthesis methods create its identity?
3. **Performance:** How does it respond to notes, velocity, articulation, and expression?
4. **Enhancement:** Which processing improves it without obscuring the source?
5. **Validation and preservation:** Does the rendered audio meet the target, and can the recipe be reproduced?

## Permanent principles

- Source quality comes before effects.
- Musical usefulness matters as much as novelty.
- Effects should complement the instrument's identity.
- Dry and processed versions should remain accessible.
- Low-frequency stereo behavior must be controlled.
- Presets must be meaningfully distinct.
- Existing libraries must be protected by backups and non-destructive versioning.
- A recipe is not validated merely because its parameters look plausible.
- Large-scale generation must be batched and audited.
- Never claim a completed build, render, test, or listening review without evidence.

## Task routing

| User task | Primary references |
|---|---|
| Create a new instrument | 01, 02, 03, 09, 10 |
| Create a genre-specific preset family | 03, 04, 05, 06, 10 |
| Create a hybrid instrument | 02, 03, 05, 08, 09 |
| Build SPACE sounds | 03, 06, 07, 08, 10 |
| Upgrade an existing preset | 01, 06, 09, 10, 11 |
| Generate a large library | 09, 10, 11, 13 |
| Implement a synth engine | 02, 06, 09, 10, 12 |
| Expand this knowledge library | 00, 13, 14, REVISION_LOG |

## Definitions

**Preset:** A saved, reproducible configuration of an instrument, samples, synthesis parameters, modulation, performance mapping, and effects.

**Sound identity:** The combination of timbre, harmonic behavior, transient, envelope, articulation, modulation, register, and performance response that makes a sound recognizable.

**Sound DNA:** A structured, editable representation of the sound's construction and behavior.

**Hybrid instrument:** A coherent instrument whose identity combines multiple source families or synthesis methods. It is more than a stack of unrelated layers.

**Enhancement:** A non-destructive change intended to improve a source sound while retaining its defining identity.

**SPACE:** A family of spatial, atmospheric, and cosmic-inspired sound-design treatments and source concepts. It is not synonymous with extreme reverb.

## Decision hierarchy

When goals conflict, prioritize:

1. User's explicit task and constraints.
2. Preservation and data integrity.
3. Musical usefulness and source identity.
4. Audio quality and technical stability.
5. CPU and memory efficiency.
6. Convenience and scale.

## Required documentation for new knowledge

Every durable addition should include:
- Definition and intended use.
- Technical mechanism.
- Strengths and limitations.
- Suitable instrument families.
- Parameter considerations.
- Failure modes.
- Validation method.
- Related documents.
- Evidence status: established, implementation-dependent, experimental, or speculative.
