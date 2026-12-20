# 06 — Effects and Signal Processing Encyclopedia

## Processing philosophy

Effects are tools, not a checklist. Select processing according to the source and musical objective. Preserve a dry path and use level-matched comparisons.

## Reverb

Families: room, chamber, hall, plate, spring, cathedral, convolution, algorithmic, ambient, shimmer, gated, reverse, freeze, and modulated.

Key controls: pre-delay, decay, early/late balance, damping, diffusion, modulation, width, wet level, and filtering.

Guidelines:
- Shorter spaces can preserve pluck and transient clarity.
- Chambers often support keys and leads without excessive wash.
- Halls support pads, strings, and sustained instruments.
- Shimmer should be restrained when the source's identity must remain clear.
- Low-frequency reverb buildup should be controlled.
- Convolution IRs must have legitimate provenance and appropriate licensing.

## Delay

Families: tape, analog-style, digital, stereo, ping-pong, multi-tap, filtered, modulated, reverse, granular, rhythmic, ducked, and cross-feedback.

Key controls: time, sync, feedback, filtering, saturation, modulation, stereo routing, ducking, and wet level.

Use delay to create rhythmic repeats, depth, motion, or a defined tail. Avoid feedback that accumulates harshness or causes uncontrolled self-oscillation.

## Chorus and ensemble

Create width and movement through small time and pitch differences. Use modest depth for keys and leads; broader ensemble motion can support pads and strings. Monitor mono compatibility and pitch instability.

## Phaser and flanger

Phasers use moving all-pass relationships; flangers use short modulated delays and comb filtering. Use them for deliberate motion, not as generic enhancement on every sound.

## Saturation and harmonic enhancement

Possible models: tube/valve-inspired, tape-inspired, transformer-inspired, console, transistor, soft clipping, waveshaping, and multiband excitation.

Control input level, harmonic profile, oversampling, mix, and output compensation. Avoid aliasing and harshness. “Analog warmth” is not a single universal curve; describe and implement the actual behavior.

## EQ and dynamic processing

Tools: parametric EQ, shelves, tilt EQ, dynamic EQ, multiband compression, transient shaping, envelope shaping, de-essing, limiting, and leveling.

Use EQ to solve audible issues, not to force every preset into the same curve. Preserve intended tonal character.

## Stereo and spatial processing

Tools: mid-side processing, micro-shift, frequency-dependent width, panning, binaural rendering, early reflections, and controlled modulation.

Guidelines:
- Keep sub and important low fundamentals stable and mono-compatible.
- Check polarity and mono fold-down.
- Do not use Haas widening indiscriminately.
- Make spatial movement optional and controllable.
- Avoid unstable phase relationships.

## Granular and spectral effects

Tools: granular delay, spectral freeze, spectral blur, spectral delay, pitch shifting, harmonic diffusion, convolution, resonator banks, and spectral morphing.

These can produce distinctive atmospheres but may blur transients, add latency, or destabilize pitch. Preserve a clear source layer where musical identity matters.

## Signal routing

Support:
- Serial inserts.
- Parallel sends.
- Per-layer processing.
- Per-oscillator processing where justified.
- Multiband routing.
- Sidechain control.
- Dry/wet blend.
- Effect bypass.
- Output compensation.
- Saved effect chains.

## Example chains

**Velvet Rhodes:** gentle preamp coloration → subtle tape saturation → mild chorus → chamber → filtered tape delay → tonal EQ.

**Expressive lead:** controlled saturation → restrained chorus → tempo-aware delay → plate/chamber → dynamic EQ if needed.

**Pluck:** transient preservation → short room/chamber → rhythmic delay → gentle width.

**Ambient pad:** harmonic balance → slow ensemble → diffusion → hall → optional restrained shimmer → controlled stereo motion.

**Bass:** tonal shaping → controlled saturation → dynamics if needed; spatial effects limited primarily to upper harmonics.

## Quality checks

Check noise, clipping, inter-sample peaks, gain staging, latency, CPU, stereo correlation, mono compatibility, and effect-tail behavior. Compare at matched loudness.
