Measurements only (no audio) of the 9 user-supplied reference samples (Beautiful sounds.rar): levels, band energy, spectral tilt, envelope, stereo correlation/width, movement.
The audio files themselves are NOT included (copyright/licence of the sample source is the owner's concern).
Chord/pitch-class detection in refs.json is unreliable (does not match file names); do not use it.
Pipeline: tools/reference/ref_analyze.py (analyse .f32 stereo @44.1k) -> compare_to_reference.py (score generated renders vs reference ranges) ; capture_engine.py records the real browser engine via headless Chromium.
