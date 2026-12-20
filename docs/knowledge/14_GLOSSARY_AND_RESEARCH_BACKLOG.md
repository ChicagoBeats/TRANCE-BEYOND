# 14 — Glossary and Research Backlog

## Glossary

**Aliasing:** False frequency components caused when signal content exceeds the representable Nyquist range or nonlinear processing is insufficiently oversampled.

**ADSR:** Attack, decay, sustain, and release envelope stages.

**Aftertouch:** MIDI performance data representing pressure after a key is initially pressed.

**Convolution:** A signal operation that applies the response of another signal, commonly an impulse response.

**Cross-modulation:** One signal or parameter modulates another engine's behavior.

**Diffusion:** A process that increases echo density or spreads energy over time/frequency, often used in reverberation and granular effects.

**Formant:** A resonant region associated with the shape of a resonant body or vocal tract.

**Granular synthesis:** Sound generation or transformation using short audio segments called grains.

**Haas effect:** Localization and width perception influenced by short inter-channel delays; can create mono and phase issues.

**Impulse response (IR):** A measured or designed response used in convolution.

**Legato:** Connected note transitions, often with special voice behavior or glide.

**Micro-detune:** Very small pitch offsets between voices or layers to create beating and width.

**Modal synthesis:** Synthesis based on resonant modes with defined frequencies, amplitudes, and decay behavior.

**Mono compatibility:** How a stereo signal behaves when summed to mono.

**Multisampling:** Recording or rendering multiple notes and/or velocities to cover an instrument's range.

**Nyquist frequency:** Half the sample rate; frequencies above it cannot be represented without aliasing.

**Oversampling:** Processing at a higher internal sample rate to reduce aliasing in nonlinear operations.

**Phase coherence:** Stable phase relationships that avoid unwanted cancellation or unstable stereo behavior.

**Resynthesis:** Reconstructing or transforming a sound from an analysis representation.

**Sound DNA:** Structured data describing the reproducible construction and behavior of a preset.

**True peak:** An estimate of the maximum reconstructed waveform peak, including inter-sample behavior.

**Wavetable:** A collection of waveform frames used as a time-varying or morphable oscillator source.

## Research backlog

These are topics to investigate and validate, not claims that a particular implementation is already available:

1. Low-CPU high-quality convolution and algorithmic reverb hybrids.
2. Phase-coherent stereo widening for playable instruments.
3. Efficient spectral morphing suitable for real-time use.
4. Expressive physical-modeling hybrids for plucked and struck instruments.
5. Grain scheduling and voice allocation for high-polyphony granular synthesis.
6. Dynamic harmonic enhancement that preserves transient identity.
7. Automatic preset similarity metrics combining parameters and audio.
8. Perceptual loudness matching for dry/wet comparisons.
9. Cross-engine preset portability and parameter translation.
10. Automated detection of poor key-zone and velocity-layer transitions.
11. Adaptive CPU budgeting for complex preset architectures.
12. Robust legacy plugin compatibility and reproducible builds.
13. Better metadata for instrument articulations and performance maps.
14. Human-in-the-loop quality review for very large preset batches.

## Evidence discipline

For every research item, record:
- Question.
- Current understanding.
- Sources or experiments.
- Implementation status.
- Known limitations.
- Next validation step.
