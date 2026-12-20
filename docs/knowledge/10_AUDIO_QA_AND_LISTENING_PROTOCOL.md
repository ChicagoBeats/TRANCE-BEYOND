# 10 — Audio QA and Listening Protocol

## Principle

Parameter inspection is not a substitute for listening. A preset can have plausible settings and still sound poor due to implementation, gain, phase, interpolation, aliasing, or interactions between modules.

## Render suite

For each playable preset, render:
1. Several notes across low, middle, and high registers.
2. Soft, medium, and hard velocity.
3. Sustained notes.
4. Short notes.
5. Chords and intervals.
6. Legato transitions where applicable.
7. Release tails.
8. Pitch bend and modulation sweeps.
9. Dry and processed versions.
10. Mono fold-down.

For soundscapes, render a longer timeline to capture evolution, loops, transitions, and tail behavior.

## Listening checks

Listen for:
- Source identity.
- Tonal balance.
- Harmonic richness.
- Transient clarity.
- Envelope quality.
- Note-to-note consistency.
- Register consistency.
- Chord separation.
- Modulation smoothness.
- Noise and artifacts.
- Harshness or muddiness.
- Stereo image and mono compatibility.
- Reverb/delay tail quality.
- Musical usefulness.

## Technical checks

Measure as appropriate:
- Peak and true peak.
- RMS or integrated loudness.
- DC offset.
- Clipping.
- Noise floor.
- Frequency response.
- Spectral aliasing indicators.
- Stereo correlation.
- Phase behavior.
- Latency.
- CPU and memory.
- Voice scaling.
- Tail handling and denormal behavior.

Measurements support listening; they do not replace it.

## Loudness-matched A/B

When comparing dry and enhanced versions:
1. Render both with the same notes and performance.
2. Match perceived loudness as closely as practical.
3. Switch without revealing which is louder.
4. Compare source identity, clarity, depth, and musicality.
5. Keep the enhancement only if it provides a genuine improvement.

## Suggested scoring rubric

Score each category from 1–10 only after the relevant test has occurred:
- Identity and distinctiveness.
- Tonal balance.
- Harmonic quality.
- Transient and envelope.
- Playability and expression.
- Spatial quality.
- Effects integration.
- Mono/stereo reliability.
- Originality.
- CPU efficiency.

A score is not valid if its test status is unknown. Record “not evaluated” rather than inventing a score.

## Acceptance levels

**Draft:** Recipe exists; no complete audio validation.

**Rendered:** Audio files generated successfully.

**Auditioned:** A person or qualified listening process has actually reviewed the audio.

**Validated:** Listening and required technical checks pass.

**Approved:** User or authorized project owner accepts the preset for library release.

## Rejection conditions

Reject or revise for:
- Clipping or uncontrolled peaks.
- Unwanted clicks or dropouts.
- Unstable pitch.
- Unintended phase cancellation.
- Poor mono translation where mono use is expected.
- Harshness, muddiness, or excessive noise.
- Weak or obscured transients.
- Poor chord clarity.
- Unmusical modulation.
- Redundant identity.
- Missing assets or broken preset state.
