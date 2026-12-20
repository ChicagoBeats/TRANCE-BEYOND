# 02 — Synthesis Engine Encyclopedia

This manual describes synthesis families, their useful roles, and important limitations. Actual sound depends on implementation quality, interpolation, oversampling, modulation, and gain structure.

## Subtractive and analog-modelled synthesis

**Mechanism:** Harmonic-rich sources are shaped by filters, envelopes, and modulation.

**Useful for:** Leads, basses, pads, plucks, brass-like synths, organs, and classic keyboard textures.

**Design controls:** Oscillator waveform, pulse width, sync, detune, filter topology, cutoff, resonance, drive, envelope amount, key tracking, and modulation.

**Watch for:** Aliasing, filter instability, excessive resonance, dullness, and overused unison.

## Wavetable synthesis

**Mechanism:** A waveform position or frame is scanned over time, often with interpolation between frames.

**Useful for:** Evolving pads, modern leads, animated basses, spectral timbres, and hybrid textures.

**Design controls:** Table selection, frame position, scan trajectory, interpolation, phase, warp, unison, and modulation.

**Watch for:** Abrupt frame transitions, aliasing, harsh spectral changes, and movement that distracts from pitch identity.

## FM and phase modulation

**Mechanism:** One oscillator modulates another's phase or frequency, producing complex sidebands.

**Useful for:** Bells, electric-piano-like tones, metallic plucks, glassy keys, basses, and complex digital timbres.

**Design controls:** Carrier/modulator ratios, modulation index, envelope depth, feedback, algorithm topology, and velocity.

**Watch for:** Unwanted harshness, unpredictable spectral density, and poor velocity scaling.

## Additive and harmonic synthesis

**Mechanism:** A tone is constructed from individual partials or grouped harmonic components.

**Useful for:** Organ tones, evolving harmonic pads, spectral instruments, controlled bells, and precise timbral morphing.

**Design controls:** Partial amplitude, phase, frequency, grouping, spectral envelopes, and time-varying harmonic profiles.

**Watch for:** CPU cost, excessive parameter complexity, and phase relationships that create unintended cancellations.

## Granular synthesis

**Mechanism:** Small audio grains are read, repositioned, overlapped, and transformed.

**Useful for:** Textures, clouds, evolving pads, atmospheric layers, transformed instruments, and soundscapes.

**Design controls:** Grain size, density, position, jitter, pitch, window, overlap, scan direction, and spatial distribution.

**Watch for:** Clicks, transient smearing, pitch instability, excessive noise, and loss of source recognition.

## Sample-based and multisample synthesis

**Mechanism:** Recorded or rendered audio is mapped across pitch, velocity, articulation, and round-robin zones.

**Useful for:** Acoustic realism, piano, strings, guitars, percussion, vocals, and hybrid sampled instruments.

**Design controls:** Key zones, velocity layers, round robins, start offsets, loop points, filters, envelopes, and release samples.

**Watch for:** Zone transitions, phase discontinuity, repetitive samples, excessive memory use, and licensing restrictions.

## Physical modeling

**Mechanism:** Mathematical models approximate vibrating strings, tubes, plates, membranes, resonators, or excitation systems.

**Useful for:** Plucked, bowed, blown, struck, and hybrid acoustic-inspired instruments.

**Design controls:** Excitation, resonator geometry, damping, stiffness, coupling, material parameters, and nonlinear behavior.

**Watch for:** CPU cost, unstable feedback, unrealistic excitation, and parameter interactions that are hard to control.

## Modal and resonator synthesis

**Mechanism:** A bank of resonant modes creates pitched or inharmonic resonances.

**Useful for:** Bells, mallets, glass, metal, wooden objects, bowls, struck textures, and hybrid instruments.

**Design controls:** Mode frequency, amplitude, decay, inharmonicity, coupling, and excitation.

**Watch for:** Unmusical partial placement, excessive ringing, and poor note scaling.

## Spectral synthesis and resynthesis

**Mechanism:** Audio is represented and manipulated as time-varying spectral components.

**Useful for:** Evolving timbres, harmonic clouds, transformations, spectral freezes, and hybrid textures.

**Design controls:** Analysis window, bin mapping, magnitude/phase, resynthesis, blur, smear, morph, and time evolution.

**Watch for:** Smearing, pre-echo, phase artifacts, latency, and loss of transient detail.

## Vector and multidimensional synthesis

**Mechanism:** Multiple sources or parameter states are blended through position or control trajectories.

**Useful for:** Morphing pads, evolving keys, layered leads, and performance-controlled timbre changes.

**Design controls:** Source corners, interpolation, trajectory, smoothing, and external control.

**Watch for:** Abrupt timbral changes, inconsistent loudness, and poorly normalized crossfades.

## Wavefolding and waveshaping

**Mechanism:** A waveform is transformed through nonlinear transfer functions.

**Useful for:** Complex harmonics, animated leads, aggressive basses, and experimental timbres.

**Design controls:** Fold amount, drive, symmetry, curve, bias, and oversampling.

**Watch for:** Aliasing, excessive harshness, and uncontrolled output gain.

## Formant and vocal-inspired synthesis

**Mechanism:** Resonant spectral regions approximate vocal tract characteristics or vowel movement.

**Useful for:** Choir-like pads, vowel leads, expressive synths, and vocal-inspired hybrids.

**Design controls:** Formant frequencies, bandwidth, vowel interpolation, excitation, and articulation.

**Watch for:** Cartoonish formants, narrow-band sound, and unnatural transitions.

## Convolution and impulse-response methods

**Mechanism:** A source is convolved with an impulse response to impose a measured or designed response.

**Useful for:** Acoustic spaces, resonant bodies, environmental textures, and special instrument models.

**Design controls:** IR selection, pre-delay, decay, damping, wet/dry, truncation, and partitioning.

**Watch for:** Latency, CPU cost, unsuitable IRs, and licensing or provenance issues.

## Hybrid engine selection

Choose a primary engine that establishes identity and secondary engines that add a specific feature. Document why each engine is present. Do not add engines merely to increase technical complexity.
