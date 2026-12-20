# Trinity VST3 — Sound Department Engineering Notes

Trinity is restricted to two oscillators, one resonant filter, two ADSR envelopes, one vibrato LFO, chorus, delay, reverb and two-band EQ. No preset in this library assumes any other synth parameter.

## Available source and processing vocabulary
- Oscillators: sine, saw, square, triangle, noise, organ. Two levels; oscillator 2 has semitone and cent detuning; global transpose and tune.
- Filter: low-pass, band-pass, high-pass with cutoff, resonance and filter ADSR amount/timing/sustain/release.
- Amplitude ADSR; vibrato LFO; chorus; delay with time and feedback; reverb with size; low/high EQ.
- No unlisted oscillator sync, FM operators, wavetable scan, arpeggiator, sequencer, granular engine, sampler, formant bank, convolution, stereo-position automation, or per-voice modulation is assumed.

## Piano & Electric Keys
**Sound target:** Keyboard tones with struck or tine-like attacks, evolving decay, and playable note definition.
**Practical recipe:** Choose oscillator waves that provide the family’s core harmonic shape; blend oscillator levels to control body versus edge; use the filter mode and cutoff to focus the spectrum; use resonance sparingly for body or strongly for a nasal/ringing character. Shape the filter ADSR for evolving brightness and the amp ADSR for articulation. Use vibrato only when pitch motion is part of the sound. Chorus adds width/modulation; delay creates repeats; reverb supplies depth; EQ makes broad low/high balance corrections.
**Typical source choices:** sine/triangle for fundamentals, saw/square for harmonics, organ for stable stacked tone, noise for breath/air.
**Limitations:** No multisampled hammer/tine attacks, velocity layers, sympathetic-string model, or realistic piano decay; the result is a playable keyboard approximation.

## Organs
**Sound target:** Sustained harmonic keyboard tones ranging from tonewheel-like warmth to hollow digital organ color.
**Practical recipe:** Choose oscillator waves that provide the family’s core harmonic shape; blend oscillator levels to control body versus edge; use the filter mode and cutoff to focus the spectrum; use resonance sparingly for body or strongly for a nasal/ringing character. Shape the filter ADSR for evolving brightness and the amp ADSR for articulation. Use vibrato only when pitch motion is part of the sound. Chorus adds width/modulation; delay creates repeats; reverb supplies depth; EQ makes broad low/high balance corrections.
**Typical source choices:** sine/triangle for fundamentals, saw/square for harmonics, organ for stable stacked tone, noise for breath/air.
**Limitations:** No drawbar bank, rotary speaker model, key-click, percussion harmonic, or tonewheel leakage control; organ presets are oscillator-based sustained approximations.

## Synth Leads
**Sound target:** Foreground monophonic or polyphonic melodic tones with expressive pitch, filter, and vibrato behavior.
**Practical recipe:** Choose oscillator waves that provide the family’s core harmonic shape; blend oscillator levels to control body versus edge; use the filter mode and cutoff to focus the spectrum; use resonance sparingly for body or strongly for a nasal/ringing character. Shape the filter ADSR for evolving brightness and the amp ADSR for articulation. Use vibrato only when pitch motion is part of the sound. Chorus adds width/modulation; delay creates repeats; reverb supplies depth; EQ makes broad low/high balance corrections.
**Typical source choices:** sine/triangle for fundamentals, saw/square for harmonics, organ for stable stacked tone, noise for breath/air.
**Limitations:** No oscillator sync, PWM, FM operators, wavetable scan, or portamento control is exposed; expressive lead behavior is limited to available tuning, vibrato and envelopes.

## Plucks, Bells & Mallets
**Sound target:** Short articulated tones with clear attacks, resonant bodies, and distinct decay profiles.
**Practical recipe:** Choose oscillator waves that provide the family’s core harmonic shape; blend oscillator levels to control body versus edge; use the filter mode and cutoff to focus the spectrum; use resonance sparingly for body or strongly for a nasal/ringing character. Shape the filter ADSR for evolving brightness and the amp ADSR for articulation. Use vibrato only when pitch motion is part of the sound. Chorus adds width/modulation; delay creates repeats; reverb supplies depth; EQ makes broad low/high balance corrections.
**Typical source choices:** sine/triangle for fundamentals, saw/square for harmonics, organ for stable stacked tone, noise for breath/air.
**Limitations:** No physical resonator or modal synthesis; bell and mallet tones use oscillator harmonics, resonance and decay as approximations.

## Strings
**Sound target:** Bowed, sustained, ensemble-like and plucked-string approximations with layered harmonic motion.
**Practical recipe:** Choose oscillator waves that provide the family’s core harmonic shape; blend oscillator levels to control body versus edge; use the filter mode and cutoff to focus the spectrum; use resonance sparingly for body or strongly for a nasal/ringing character. Shape the filter ADSR for evolving brightness and the amp ADSR for articulation. Use vibrato only when pitch motion is part of the sound. Chorus adds width/modulation; delay creates repeats; reverb supplies depth; EQ makes broad low/high balance corrections.
**Typical source choices:** sine/triangle for fundamentals, saw/square for harmonics, organ for stable stacked tone, noise for breath/air.
**Limitations:** No bow model, legato transitions, round robins, articulations, or sampled ensemble; sustained synthetic string-like tones only.

## Brass & Winds
**Sound target:** Breathy, reedy, brassy and orchestral wind-like tones shaped through oscillator balance and filtering.
**Practical recipe:** Choose oscillator waves that provide the family’s core harmonic shape; blend oscillator levels to control body versus edge; use the filter mode and cutoff to focus the spectrum; use resonance sparingly for body or strongly for a nasal/ringing character. Shape the filter ADSR for evolving brightness and the amp ADSR for articulation. Use vibrato only when pitch motion is part of the sound. Chorus adds width/modulation; delay creates repeats; reverb supplies depth; EQ makes broad low/high balance corrections.
**Typical source choices:** sine/triangle for fundamentals, saw/square for harmonics, organ for stable stacked tone, noise for breath/air.
**Limitations:** No breath controller, reed/bore model, brass nonlinear behavior or articulations; wind and brass colors are synthesized approximations.

## Guitars & Plucked Strings
**Sound target:** Plucked string approximations with pick-like attack, resonant body emphasis and controlled sustain.
**Practical recipe:** Choose oscillator waves that provide the family’s core harmonic shape; blend oscillator levels to control body versus edge; use the filter mode and cutoff to focus the spectrum; use resonance sparingly for body or strongly for a nasal/ringing character. Shape the filter ADSR for evolving brightness and the amp ADSR for articulation. Use vibrato only when pitch motion is part of the sound. Chorus adds width/modulation; delay creates repeats; reverb supplies depth; EQ makes broad low/high balance corrections.
**Typical source choices:** sine/triangle for fundamentals, saw/square for harmonics, organ for stable stacked tone, noise for breath/air.
**Limitations:** No string excitation, pickup model, fret noise, pick position, body impulse response or realistic slide articulation.

## Vocals & Choirs
**Sound target:** Vowel-like, breathy, choral and formant-inspired synthetic tones; not sampled human performances.
**Practical recipe:** Choose oscillator waves that provide the family’s core harmonic shape; blend oscillator levels to control body versus edge; use the filter mode and cutoff to focus the spectrum; use resonance sparingly for body or strongly for a nasal/ringing character. Shape the filter ADSR for evolving brightness and the amp ADSR for articulation. Use vibrato only when pitch motion is part of the sound. Chorus adds width/modulation; delay creates repeats; reverb supplies depth; EQ makes broad low/high balance corrections.
**Typical source choices:** sine/triangle for fundamentals, saw/square for harmonics, organ for stable stacked tone, noise for breath/air.
**Limitations:** No actual vocal samples, formant filter bank, phoneme engine, consonant articulation or choir ensemble modeling.

## Basses
**Sound target:** Playable low-frequency instruments from clean sub foundations to rich Reese-like and orchestral bass tones.
**Practical recipe:** Choose oscillator waves that provide the family’s core harmonic shape; blend oscillator levels to control body versus edge; use the filter mode and cutoff to focus the spectrum; use resonance sparingly for body or strongly for a nasal/ringing character. Shape the filter ADSR for evolving brightness and the amp ADSR for articulation. Use vibrato only when pitch motion is part of the sound. Chorus adds width/modulation; delay creates repeats; reverb supplies depth; EQ makes broad low/high balance corrections.
**Typical source choices:** sine/triangle for fundamentals, saw/square for harmonics, organ for stable stacked tone, noise for breath/air.
**Limitations:** No dedicated subharmonic generator, multiband saturation, phase alignment, speaker translation, or physical electric-bass string model.

## Pads & Atmospheres
**Sound target:** Non-percussive sustained textures with slow envelopes, evolving harmonics, and spacious tails.
**Practical recipe:** Choose oscillator waves that provide the family’s core harmonic shape; blend oscillator levels to control body versus edge; use the filter mode and cutoff to focus the spectrum; use resonance sparingly for body or strongly for a nasal/ringing character. Shape the filter ADSR for evolving brightness and the amp ADSR for articulation. Use vibrato only when pitch motion is part of the sound. Chorus adds width/modulation; delay creates repeats; reverb supplies depth; EQ makes broad low/high balance corrections.
**Typical source choices:** sine/triangle for fundamentals, saw/square for harmonics, organ for stable stacked tone, noise for breath/air.
**Limitations:** No granular/spectral engine or independent layer motion; slow envelopes, oscillator detune, chorus, delay and reverb create sustained tonal textures. Keep these non-percussive.

## Space & Sci-Fi
**Sound target:** Non-percussive cosmic tones, transmissions, portals, drones and dimensional sweeps.
**Practical recipe:** Choose oscillator waves that provide the family’s core harmonic shape; blend oscillator levels to control body versus edge; use the filter mode and cutoff to focus the spectrum; use resonance sparingly for body or strongly for a nasal/ringing character. Shape the filter ADSR for evolving brightness and the amp ADSR for articulation. Use vibrato only when pitch motion is part of the sound. Chorus adds width/modulation; delay creates repeats; reverb supplies depth; EQ makes broad low/high balance corrections.
**Typical source choices:** sine/triangle for fundamentals, saw/square for harmonics, organ for stable stacked tone, noise for breath/air.
**Limitations:** No dedicated Doppler path, granular particles, spectral freeze, convolution or spatial trajectory engine; use pitch/tuning, filter motion, delay and reverb to suggest space.

## Synthetic Energy Effects
**Sound target:** Original tonal energy pulses, beams, frequency surges and power-state effects; not weapon simulations.
**Practical recipe:** Choose oscillator waves that provide the family’s core harmonic shape; blend oscillator levels to control body versus edge; use the filter mode and cutoff to focus the spectrum; use resonance sparingly for body or strongly for a nasal/ringing character. Shape the filter ADSR for evolving brightness and the amp ADSR for articulation. Use vibrato only when pitch motion is part of the sound. Chorus adds width/modulation; delay creates repeats; reverb supplies depth; EQ makes broad low/high balance corrections.
**Typical source choices:** sine/triangle for fundamentals, saw/square for harmonics, organ for stable stacked tone, noise for breath/air.
**Limitations:** No dedicated energy simulation, transient designer or multi-stage modulation; tonal pulses and beams are approximated with envelopes, oscillator intervals, resonance and effects.

## Motion & Texture
**Sound target:** Audible movement behaviors including flutter, tremble, ripple, breath, rotation, drift and spectral fracture.
**Practical recipe:** Choose oscillator waves that provide the family’s core harmonic shape; blend oscillator levels to control body versus edge; use the filter mode and cutoff to focus the spectrum; use resonance sparingly for body or strongly for a nasal/ringing character. Shape the filter ADSR for evolving brightness and the amp ADSR for articulation. Use vibrato only when pitch motion is part of the sound. Chorus adds width/modulation; delay creates repeats; reverb supplies depth; EQ makes broad low/high balance corrections.
**Typical source choices:** sine/triangle for fundamentals, saw/square for harmonics, organ for stable stacked tone, noise for breath/air.
**Limitations:** Only vibrato is a true LFO and it modulates pitch; no amplitude/filter LFO, step sequencer or independent motion lanes are available.

## Experimental
**Sound target:** Unusual harmonic, inharmonic, noisy, unstable and nonlinear-inspired playable tones within the available engine.
**Practical recipe:** Choose oscillator waves that provide the family’s core harmonic shape; blend oscillator levels to control body versus edge; use the filter mode and cutoff to focus the spectrum; use resonance sparingly for body or strongly for a nasal/ringing character. Shape the filter ADSR for evolving brightness and the amp ADSR for articulation. Use vibrato only when pitch motion is part of the sound. Chorus adds width/modulation; delay creates repeats; reverb supplies depth; EQ makes broad low/high balance corrections.
**Typical source choices:** sine/triangle for fundamentals, saw/square for harmonics, organ for stable stacked tone, noise for breath/air.
**Limitations:** No true FM, additive partial editor, wavetable, nonlinear feedback network or microtonal scale map; unusual tones rely on available waves, detune, resonance and effects.

## Cinematic & Transitions
**Sound target:** Playable and triggered cinematic rises, falls, swells, reveals, passes and dissolves.
**Practical recipe:** Choose oscillator waves that provide the family’s core harmonic shape; blend oscillator levels to control body versus edge; use the filter mode and cutoff to focus the spectrum; use resonance sparingly for body or strongly for a nasal/ringing character. Shape the filter ADSR for evolving brightness and the amp ADSR for articulation. Use vibrato only when pitch motion is part of the sound. Chorus adds width/modulation; delay creates repeats; reverb supplies depth; EQ makes broad low/high balance corrections.
**Typical source choices:** sine/triangle for fundamentals, saw/square for harmonics, organ for stable stacked tone, noise for breath/air.
**Limitations:** No dedicated riser generator, reverse playback, transient layer or multiband impact designer; transitions are synthesized from envelopes, pitch offsets and effects.

## Creature & Environmental
**Sound target:** Synthetic creature breaths, alien calls, environmental hums, wind-like tones and material resonances.
**Practical recipe:** Choose oscillator waves that provide the family’s core harmonic shape; blend oscillator levels to control body versus edge; use the filter mode and cutoff to focus the spectrum; use resonance sparingly for body or strongly for a nasal/ringing character. Shape the filter ADSR for evolving brightness and the amp ADSR for articulation. Use vibrato only when pitch motion is part of the sound. Chorus adds width/modulation; delay creates repeats; reverb supplies depth; EQ makes broad low/high balance corrections.
**Typical source choices:** sine/triangle for fundamentals, saw/square for harmonics, organ for stable stacked tone, noise for breath/air.
**Limitations:** No field-recording library, animal vocal model, physical environment model or spatial occlusion; these are synthetic tonal interpretations.

## Arps & Sequence-Style Tones
**Sound target:** Playable repeating-note and rhythmic tonal patterns suggested by short decays, delays and modulation; no percussion.
**Practical recipe:** Choose oscillator waves that provide the family’s core harmonic shape; blend oscillator levels to control body versus edge; use the filter mode and cutoff to focus the spectrum; use resonance sparingly for body or strongly for a nasal/ringing character. Shape the filter ADSR for evolving brightness and the amp ADSR for articulation. Use vibrato only when pitch motion is part of the sound. Chorus adds width/modulation; delay creates repeats; reverb supplies depth; EQ makes broad low/high balance corrections.
**Typical source choices:** sine/triangle for fundamentals, saw/square for harmonics, organ for stable stacked tone, noise for breath/air.
**Limitations:** No arpeggiator or step sequencer; the host/MIDI clip must supply note patterns. Trinity provides the short-decay/echoing playable tone only.

## Electronic Performance Keys
**Sound target:** Punchy, clean, performance-oriented electronic keyboard tones with bright definition and controlled effects.
**Practical recipe:** Choose oscillator waves that provide the family’s core harmonic shape; blend oscillator levels to control body versus edge; use the filter mode and cutoff to focus the spectrum; use resonance sparingly for body or strongly for a nasal/ringing character. Shape the filter ADSR for evolving brightness and the amp ADSR for articulation. Use vibrato only when pitch motion is part of the sound. Chorus adds width/modulation; delay creates repeats; reverb supplies depth; EQ makes broad low/high balance corrections.
**Typical source choices:** sine/triangle for fundamentals, saw/square for harmonics, organ for stable stacked tone, noise for breath/air.
**Limitations:** This is a generic category of clean, direct, performance-oriented electronic keys, not a hardware emulation or copied preset bank.

## Polished Electronic Layers
**Sound target:** Wide, polished, layered electronic tones with contemporary sheen; descriptions are generic and do not copy commercial presets.
**Practical recipe:** Choose oscillator waves that provide the family’s core harmonic shape; blend oscillator levels to control body versus edge; use the filter mode and cutoff to focus the spectrum; use resonance sparingly for body or strongly for a nasal/ringing character. Shape the filter ADSR for evolving brightness and the amp ADSR for articulation. Use vibrato only when pitch motion is part of the sound. Chorus adds width/modulation; delay creates repeats; reverb supplies depth; EQ makes broad low/high balance corrections.
**Typical source choices:** sine/triangle for fundamentals, saw/square for harmonics, organ for stable stacked tone, noise for breath/air.
**Limitations:** This is a generic polished layered electronic sound category, not a reproduction of commercial presets, samples or a branded sound bank.

## Hybrid Instrument Textures
**Sound target:** Cross-family playable tones that combine recognizable instrument cues with synthetic layers.
**Practical recipe:** Choose oscillator waves that provide the family’s core harmonic shape; blend oscillator levels to control body versus edge; use the filter mode and cutoff to focus the spectrum; use resonance sparingly for body or strongly for a nasal/ringing character. Shape the filter ADSR for evolving brightness and the amp ADSR for articulation. Use vibrato only when pitch motion is part of the sound. Chorus adds width/modulation; delay creates repeats; reverb supplies depth; EQ makes broad low/high balance corrections.
**Typical source choices:** sine/triangle for fundamentals, saw/square for harmonics, organ for stable stacked tone, noise for breath/air.
**Limitations:** Only two oscillators are available, so hybrids can combine at most two simple source waveforms at once; they cannot reproduce complex multi-mic or multi-layer sample instruments.
