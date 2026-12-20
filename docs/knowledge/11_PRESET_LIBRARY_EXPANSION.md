# 11 — Preset Library Expansion and Deduplication

## Core rule

Scale through meaningful musical diversity, not random parameter changes.

## Dimensions of useful variation

A new preset may be meaningfully distinct through:
- Different instrument identity.
- Different synthesis engine or topology.
- Different harmonic structure.
- Different transient or decay behavior.
- Different articulation.
- Different register design.
- Different modulation behavior.
- Different performance mapping.
- Different layer architecture.
- Different genre application.
- Different spatial design.
- Different musical role.

A change only in output gain, tiny cutoff movement, or reverb amount is generally not enough to justify a new preset.

## Batch workflow

1. Define a collection brief.
2. Define families and intended distinctions.
3. Generate a small pilot batch.
4. Render and audition the pilot.
5. Refine the generation rules.
6. Generate a controlled batch.
7. Run schema and asset checks.
8. Run similarity analysis.
9. Listen to representatives and flagged near-duplicates.
10. Approve, revise, or reject.
11. Update catalog and revision log.
12. Back up the approved release.

## Similarity checks

Use complementary methods:
- Exact parameter comparison.
- Canonical parameter hashes.
- Asset hashes.
- Spectral descriptors.
- Envelope descriptors.
- Transient features.
- Modulation behavior.
- Render embeddings or audio similarity measures.
- Human listening.

Do not rely on one threshold. Similarity algorithms can miss meaningful performance differences or flag intentionally related variations.

## Family design

Each family should define:
- Parent concept.
- Sonic identity.
- Variation axes.
- Fixed identity constraints.
- Allowed parameter ranges.
- Forbidden superficial variations.
- Target applications.
- Quality criteria.
- Naming convention.

## Protecting large existing libraries

Before any batch operation:
- Make a verified backup.
- Create a manifest.
- Record file counts and checksums.
- Work in a separate output location.
- Never overwrite source assets.
- Validate import and loading.
- Preserve original IDs and references.
- Maintain a rollback plan.

## Database organization

Recommended entities:
- Presets.
- Preset versions.
- Engines.
- Assets.
- Tags.
- Categories.
- Render files.
- QA results.
- Dependencies.
- Change history.

Use stable IDs and indexes. Avoid relying on folder names as the only identity mechanism.

## Scale planning

Generate in manageable batches sized according to rendering time, memory, CPU, and review capacity. A million unvalidated files are not a professional library. Use staged approval and publish only validated collections.
