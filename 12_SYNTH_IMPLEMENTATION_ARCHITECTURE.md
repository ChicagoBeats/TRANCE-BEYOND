# 12 — Synthesizer Implementation Architecture

## Architectural layers

1. Audio host/plugin interface.
2. Voice management and MIDI.
3. Instrument engine abstraction.
4. Oscillator, sample, resonator, and synthesis modules.
5. Filter and nonlinear processing.
6. Modulation system.
7. Layer and routing graph.
8. Effects engine.
9. Preset serialization and migration.
10. Asset management.
11. UI and accessibility.
12. Diagnostics, testing, and offline rendering.

## Engine interface

Define stable interfaces for:
- Initialization and sample-rate changes.
- Note-on and note-off.
- MIDI expression.
- Parameter updates.
- Audio rendering.
- State save/load.
- Resource release.
- Engine version and capability reporting.

Keep the real-time audio thread free from blocking file operations, uncontrolled memory allocation, locks with unpredictable waits, and UI work.

## Real-time DSP requirements

- Preallocate buffers where practical.
- Avoid file I/O in the audio callback.
- Avoid unbounded loops and allocations in real-time code.
- Smooth parameter changes.
- Handle denormals.
- Manage voice stealing deliberately.
- Handle sample-rate changes.
- Prevent invalid floating-point states.
- Test maximum polyphony and effect load.
- Ensure thread-safe parameter communication.

## Effects graph

Represent routing explicitly. Support serial, parallel, send/return, per-layer, and selected multiband paths. Prevent accidental feedback loops unless the effect is designed and bounded for feedback.

## Preset serialization

Serialize:
- Engine identifiers and versions.
- Parameter values.
- Modulation assignments.
- Layer structure.
- Routing.
- Asset references.
- Performance mappings.
- Preset metadata.

Provide schema versions and migrations. Unknown fields should not corrupt state. Validate values before loading.

## Compatibility

For legacy Windows and DAW support:
- Confirm supported compiler and runtime.
- Confirm plugin SDK and architecture.
- Build the required plugin format for the host.
- Test in the actual target host.
- Do not assume format support based on a modern host.
- Provide separate builds when different hosts require different formats.

For the stated legacy target, VST2 may be required for FL Studio 11; provide a separate VST3 for modern hosts when the licensing and toolchain permit. Verify actual compatibility rather than promising it from source code alone.

## CPU and memory

Measure:
- Per-voice CPU.
- Per-effect CPU.
- Worst-case polyphony.
- Sample memory.
- Streaming performance.
- Preset load time.
- UI responsiveness.
- Offline render throughput.

Use quality/performance modes only when their behavior is documented and audible differences are understood.

## Testing

Include unit tests for parameter ranges, DSP primitives, serialization, migration, routing, and edge cases. Include integration tests for MIDI, automation, preset load/save, sample-rate changes, host lifecycle, and plugin scanning.

## UI

Controls must be functional, labeled, automatable where appropriate, and accurately reflect engine state. A visual control that does not affect DSP is a defect. Support keyboard navigation and scalable layouts where feasible.

## Delivery discipline

Separate completed, compiled, tested, and host-verified statuses. Include build instructions, dependencies, known limitations, and reproducible test steps.
