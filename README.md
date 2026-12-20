# TRUE MAGIC 0.6
16,480 generated presets: 2,000 each of Lead, Pad, Key, Piano, Brass, Flute, Trumpet, Horn; 20 each of 24 more, unison (1-7), pitch and mod wheels.
Wavetable generator: NEW, < > by table number; Position, Scan (LFO), Morph (filter envelope), Level.
New: 400 generated (includes Wide Lead, Stage Keys, Dance Stack, Morph) factory presets (not yet checked by ear), your mockup as the main view, chorus, phaser, flanger, EQ.
Dimmed "Not yet": FM freq/feedback, arpeggiator, performance buttons, Compare area.
New: one-shot folder (WAV/AIFF, subfolders, remembered), Random sound, Deep panel (sample level, tune, start, reverse, FM).
Still to come: Union-style wavetable generator, Nord/Nexus-inspired presets, deeper modular-style Deep section.
**Build:** push to GitHub, open Actions, download `TRUE-MAGIC-windows`.
Local: `cmake -B build -A x64` then `cmake --build build --config Release`.
Copy `TRUE MAGIC.vst3` to `C:\Program Files\Common Files\VST3`.

**Status:** not yet compiled or tested.

## Implemented
16 oscillators (saw, pulse, triangle, sine, noise), 16-voice polyphony, multimode filter with drive,
amp and filter ADSR, sine LFO, delay, reverb, DAW automation and state saving,
110 knobs, 25 faders, one animated skin, Skin base class, on-screen keyboard.

## Roadmap
1. Compile, fix errors, check sound and CPU
2. Unison, sync, ring mod, FM, more envelopes and LFOs, modulation assignment
3. Wavetable and sample engines, more filters
4. Full effects list
5. Preset browser and factory library
6. Skin selector and the other 19 skins; GPU rendering
