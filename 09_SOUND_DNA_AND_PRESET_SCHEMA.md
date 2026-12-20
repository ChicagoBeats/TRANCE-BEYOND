# 09 — Sound DNA and Preset Schema

## Purpose

Sound DNA makes a preset reproducible, searchable, editable, comparable, and safely versioned.

## Required fields

```yaml
schema_version: "1.0"
preset_id: "unique-stable-id"
name: "Descriptive Preset Name"
version: 1
status: "draft | rendered | auditioned | validated | approved"
creation_type: "new | enhancement | hybrid"
instrument_family: "keys"
subfamily: "electric-piano-inspired"
genre_tags:
  - "Neo-Soul"
  - "Quiet Storm"
sonic_identity:
  description: "Warm, rounded electric-key character with a soft tine transient."
  brightness: "moderate"
  harmonic_density: "moderate"
  transient: "soft-defined"
  sustain: "natural-decay"
  motion: "subtle"
synthesis:
  primary_engine: "sample-based | subtractive | FM | ..."
  secondary_engines: []
  oscillator_or_source_configuration: {}
  filter_configuration: {}
  envelope_configuration: {}
  modulation_matrix: []
layers: []
performance:
  polyphony: 16
  mono_legato: false
  glide_ms: 0
  velocity_mapping: []
  modwheel_mapping: []
  aftertouch_mapping: []
  pitch_bend_range: 2
effects:
  routing: []
  dry_wet: 0.0
  output_gain_db: 0.0
audio_assets:
  samples: []
  impulse_responses: []
  licenses_or_provenance: []
quality:
  render_status: "not-rendered"
  listening_status: "not-auditioned"
  loudness_matched_ab: false
  mono_checked: false
  clipping_checked: false
  notes: []
compatibility:
  sample_rate_support: []
  plugin_formats: []
  host_tests: []
resources:
  estimated_cpu: "unknown"
  estimated_memory_mb: null
history:
  parent_preset_id: null
  changes: []
  created_at: "ISO-8601 timestamp"
```

This is a template. Adapt field types and required values to the actual synth implementation. Do not store misleading defaults as measured facts.

## Identity and fingerprints

Use multiple layers of identification:
- Stable preset ID.
- Canonical parameter serialization.
- Asset hashes.
- Engine/version identifier.
- Render fingerprint.
- Metadata tags.
- Similarity metrics.

A single audio fingerprint cannot fully determine whether two presets are musically redundant. Compare both parameter structure and rendered audio.

## Versioning

Never mutate an approved original in place. Create a child version or a separate enhanced preset linked to its parent.

Record:
- What changed.
- Why it changed.
- What was preserved.
- Render files.
- Listening notes.
- Test results.
- Rollback path.

## Reproducibility

A preset is reproducible only when its required engine version, parameter values, assets, and dependencies are available. Document missing or external dependencies.

## Naming

Use names that communicate identity, not empty adjectives. Avoid excessive suffixes such as “Final 2,” “Best,” or random numbers. Keep names unique within the library and preserve stable IDs even when display names change.
