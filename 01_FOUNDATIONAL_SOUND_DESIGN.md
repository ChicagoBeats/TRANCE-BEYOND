# 01 — Foundational Sound Design

## 1. Start with an audible target

Before choosing oscillators or effects, describe the intended result in concrete terms:
- Instrument identity: Rhodes, analog lead, bell, bowed string, pluck, pad, bass, etc.
- Role: lead, chordal instrument, bass foundation, counter-melody, texture, transition, drone, or one-shot.
- Character: warm, glassy, woody, metallic, soft, aggressive, airy, intimate, dense, hollow, organic, synthetic.
- Motion: static, evolving, pulsing, breathing, wavering, rhythmic, expressive.
- Register and polyphony.
- Transient and decay behavior.
- Performance controls.
- Dry/wet spatial intent.

Avoid vague objectives such as “make it huge” without defining what huge means: harmonic density, low-frequency weight, stereo size, sustain, transient impact, or perceived depth.

## 2. Source-first construction

Build the core timbre before adding a large effects chain.

A useful order:
1. Oscillator/sample/model selection.
2. Pitch and phase relationships.
3. Harmonic balance.
4. Filter and resonance.
5. Transient and envelope.
6. Modulation and organic variation.
7. Layer balance.
8. Performance mapping.
9. Effects.
10. Final gain and tonal balance.

If the source is thin, harsh, or musically weak, diagnose its synthesis first. Reverb and saturation cannot reliably repair every source defect.

## 3. Harmonic architecture

Evaluate:
- Fundamental strength.
- Even and odd harmonic distribution.
- Inharmonic partials where appropriate.
- Spectral centroid and brightness.
- Harmonic density.
- Register-dependent changes.
- Dynamic changes with velocity.
- Intermodulation or aliasing artifacts.

Do not automatically maximize harmonic content. A soft sine-based tone may be correct for a pure sub, a mellow flute-like lead, or a rounded bell. A complex spectrum may be correct for brass, strings, or aggressive synths.

## 4. Transient, sustain, and release

The transient establishes recognition and articulation. The sustain establishes body and continuity. The release determines how the instrument leaves space for subsequent notes.

Evaluate these separately:
- Attack time and shape.
- Initial noise or pick/bow/breath component.
- Decay curve.
- Sustain stability or evolution.
- Release curve.
- Velocity-dependent transient.
- Legato transitions.
- Note overlap and voice stealing.

A pluck should retain its attack after effects. A pad may intentionally have a slow onset. A bell needs a recognizable strike and a musically useful decay.

## 5. Modulation and movement

Movement should have a purpose:
- Vibrato: pitch expression.
- Tremolo: amplitude movement.
- Chorus: time/pitch variation and ensemble width.
- Phaser/flanger: moving spectral notches or comb filtering.
- Filter modulation: timbral evolution.
- Granular motion: particle-level texture.
- Spatial motion: position or width changes.

Use multiple slow movements only when they remain coherent. Avoid random modulation that makes tuning, pitch center, or stereo placement unstable.

## 6. Register and polyphony

Test sounds across the keyboard. A preset may work beautifully in one octave and fail elsewhere due to:
- Excessive low-frequency buildup.
- Brightness becoming piercing in the upper register.
- Sample-zone discontinuities.
- Unnatural formant shifts.
- Voice stacking and phase cancellation.
- Excessive release overlap.
- Poor voice-stealing behavior.

Design register-aware layers or key tracking where justified.

## 7. Performance is part of the sound

Map velocity, mod wheel, aftertouch, pitch bend, expression, and key tracking intentionally.

Examples:
- Velocity can change filter brightness, transient level, sample layer, or articulation.
- Mod wheel can introduce vibrato, open a filter, increase a secondary layer, or increase spatial movement.
- Aftertouch can add pressure, brightness, or controlled modulation.
- Pitch bend range should fit the instrument's identity.
- Glide should be available where musically appropriate, not imposed on every preset.

## 8. Enhancement philosophy

Use processing to solve or emphasize a specific musical objective:
- EQ for tonal balance.
- Saturation for harmonic density and perceived warmth.
- Compression for dynamic control.
- Chorus for ensemble movement.
- Delay for rhythmic or spatial reflections.
- Reverb for acoustic or atmospheric depth.
- Stereo tools for placement and width.

Preserve a dry reference and compare at matched loudness.

## 9. Common failure modes

- Too much reverb masks articulation.
- Excessive stereo width causes weak mono compatibility.
- Over-saturation creates harshness or loses transient definition.
- Excessive unison causes phase instability and low-end loss.
- Random LFOs create seasick pitch movement.
- Long releases blur chord changes.
- Overly bright upper harmonics become fatiguing.
- Presets differ only by output level or reverb amount.
- A sound is evaluated from a single note rather than musical phrases.

## 10. Design record

For each sound, record the target, synthesis method, key parameters, performance mapping, effects, expected behavior, test renders, listening notes, and unresolved issues.
