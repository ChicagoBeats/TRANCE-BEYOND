# 08 — Advanced Sound Design

## Modulation architecture

Use a modulation matrix with explicit source, destination, amount, polarity, curve, rate, sync mode, and smoothing.

Sources may include:
- LFOs.
- Envelopes.
- Step sequencers.
- Random and sample-and-hold sources.
- Velocity.
- Key tracking.
- Mod wheel.
- Aftertouch.
- Expression.
- MIDI CC.
- Audio followers.
- XY controllers.

Destinations may include oscillator pitch, phase, wavetable position, pulse width, filter cutoff/resonance, amplitude, pan, effect sends, grain parameters, spectral controls, and layer balance.

Avoid uncontrolled modulation stacking. Document modulation ranges and test extreme control positions.

## Envelopes

Support ADSR and, where useful, multi-stage or drawable envelopes. Consider curves, velocity scaling, loop modes, key scaling, and retrigger behavior.

Use separate envelopes for amplitude, filter, pitch, modulation, and effects when justified.

## XY and vector control

An XY pad can control two parameters or blend four sources. Normalize output and smooth trajectories. Define corners and center states clearly. Ensure all positions remain musically usable.

## Granular design

Important variables:
- Grain duration.
- Grain density.
- Overlap.
- Window shape.
- Position scan.
- Position randomness.
- Pitch distribution.
- Pan distribution.
- Playback direction.
- Source modulation.
- Grain envelope.

A granular engine should expose coherent presets and safe parameter limits. Prevent clicks, excessive CPU, and accidental output spikes.

## Spectral processing

Possible operations:
- Spectral freeze.
- Blur and smear.
- Frequency shifting.
- Partial extraction.
- Harmonic resynthesis.
- Spectral morphing.
- Formant movement.
- Time-frequency delay.
- Spectral diffusion.

Track latency and transient behavior. Preserve phase or use a suitable reconstruction strategy. Not every operation is appropriate for a playable pitched instrument.

## Resonator systems

Use modal banks, tuned resonators, sympathetic strings, physical resonances, or custom resonator networks. Define frequency ratios, decay, damping, coupling, and excitation.

## Organic variation

Subtle drift, wow/flutter, breath/noise, bow movement, pick variation, and micro-timing can make a sound less static. Keep variation bounded and repeatable where preset reproducibility is required.

## Motion hierarchy

Use a hierarchy:
1. Primary movement defines identity.
2. Secondary movement adds life.
3. Tertiary movement adds detail.

Avoid multiple competing cyclic movements. For musical sounds, preserve a stable pitch center and phrase intelligibility.

## Experimental concepts

Explore new combinations, but label them accurately:
- Established technique: documented and implemented.
- Implementation-dependent: behavior depends on algorithm and settings.
- Experimental: requires listening and stability validation.
- Speculative: concept only, not yet proven.

Never present speculative concepts as working DSP.
