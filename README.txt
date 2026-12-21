TRANCE - native JUCE synth (no WebView2, no browser)

Build: push this folder to a GitHub repo -> Actions -> "Build Trance (Windows)" -> download artifact.
Artifact has VST3\Trance.vst3, Standalone\Trance.exe, install.bat.
install.bat copies the VST3 to C:\Program Files\Common Files\VST3 (the standard VST3 folder).

TOP BAR (two rows, always visible)
  Row 1:  one tab per interface (Silver, Browser, Custom Tone, Studio, Motion, Traveler)  |  Quality  |  Size
  Row 2:  < preset name >  Star  Rnd  Undo  Redo  Library  |  Oct-  Oct  Oct+  Hold  Panic  |  Options
  Click the preset name (or Library, or the name printed on the artwork) to open the preset library.
  The Library has Sources (6 banks, Favorites, My Presets) > Categories > Presets, search across everything,
  stars, Save as / Delete / Import / Export for your own presets (stored in <AppData>/Trance/Presets).
  Banks: Factory (8), Trinity (500 authored sounds in 20 departments, mapped onto this engine - see tools/gen_trinity.py
  for what could not be mapped), Zensphere / Tranquillity / Space / Fantasy (100 generated presets in each of 8 categories).
  Rnd = a random generated preset.  Undo / Redo cover preset loads and every knob / fader / button change.
  Mouse wheel over the preset name, the < > buttons or the Left / Right arrow keys flip through presets.
KEYBOARD
  Computer keys play notes:  A W S E D F T G Y H U J K O L P     Z / X = octave down / up     Hold = sustain latch
  Esc = panic     Ctrl+Z / Ctrl+Shift+Z = undo / redo     Alt+1..6 = switch interface
  On-screen keys: drag across them to glide; clicking lower on a key plays harder. Oct-/Oct+ shifts both keyboards.
  (Some DAWs keep the computer keyboard for themselves; the on-screen keys and MIDI always work.)

Options menu: Quality | Window size | Oscillator wave | Custom animations | Panic | Reset preset | Help.
Quality:  Low = 4 voices, 2 unison, reverb off, UI redraws 4x/sec
          Medium = 8 voices, 4 unison     High = 16 voices, 6 unison     Ultra = 32 voices, 8 unison
Quality is saved with your project and is not changed by presets.

Interfaces (skins): the six tabs in the top bar, in this order:
  1 Silver   2 Browser   3 CustomTone   4 Studio   5 Motion (default)   6 Traveler
Artwork is Assets/skin_1.jpg ... skin_6.jpg (1672 x 941). Control positions for each are in Source/Skins.h.
Every knob / fader / power button that has an equivalent in the engine is live on every interface and they all
edit the same parameters, so switching interface never changes the sound. Reverb, chorus, phaser, delay and
anything else the engine does not have yet is artwork only. The chosen interface is saved with the project.
Faders show a cyan level line and cap on top of the baked handle (the baked handle itself cannot move).

engine test (any PC with g++):  g++ -O2 -std=c++17 tools/engine_test.cpp -o engine_test && ./engine_test

Custom animations (Options > Custom Animations): EVERYTHING IS OFF by default, so nothing moves on boot and the
editor runs no timer at all. Switch on only what you want:
  - Live Voices / CPU readout   (updates max 10x/sec, only the top strip repaints)
  - Keyboard glow from MIDI     (mouse-clicked keys always show; MIDI glow is opt-in)
Animations only run while the editor window is visible and only for the active tab's screen.
The choice is saved with the project.

Presets: all presets live in Source/Presets.h. tools/preset_test.cpp checks every preset (ids, ranges, audio at all
4 qualities / 3 sample rates / 5 block sizes) plus 400 random fuzz sets. GitHub runs it before every Windows build.
  g++ -O2 -std=c++17 tools/preset_test.cpp -o preset_test && ./preset_test

Reverb: there is now a real Reverb amount parameter (default 0.16 = the old fixed level); presets carry their own.
Preset tests also cover every bank:  g++ -O2 -std=c++17 tools/preset_test.cpp -o preset_test && ./preset_test

BROWSER screen: the six painted tabs now work (Browser with search and User presets, Arpeggio, Modulation,
Effects, Sequencer, Presets). Arp / sequencer / mono / glide / polyphony are not changed by loading presets.
Still artwork only: Add Layer, Remove Layer, Split, reverb pre-delay, the Amp Modifier "on" button.

LIBRARY (NEXUS5-style browser, new)
  Sources:  8 banks ... Favorites, My Presets, History (last 100 loaded, saved between sessions), and your own Bookmark folders.
  Right-click a preset: Add to bookmarks (pick or create a folder), Find similar sounds (100 closest in the same category,
  searched over its first 4000 presets), Remove from this folder, Rename (My Presets).  Right-click a folder to delete it.
  Type filter (top right): Bass / Lead / Pad / Pluck / Keys / Arp / Seq / Bells / FX. Rows show a type prefix (BA, LD, PD ...).
  Footer: Bookmark current..., New folder..., Audition (plays a C major chord with the current sound).
  PALACE (110,000 presets, 120 categories) and every other bank are listed as sources and searchable.
  Files: <AppData>/Trance/history.txt, bookmarks.txt, favorites.txt.
  Not compiled here: the first GitHub run is the first real compile of this change.

=====================================================================================
UPDATE (blend of the web preview + native library) - what changed in this zip
  ENGINE (done, tested by tools/blend_test.cpp, runs on GitHub before every build):
    * One-shot SAMPLER: .wav/.aif/.flac/.ogg (up to 30 s) plays on every key, pitched from middle C, blended with the
      synth by "Sample Blend" (smpMix), "Sample Pitch" (smpTune), "Sample Loop" (smpLoop). Default OFF = old sounds unchanged.
    * 8-MACRO FIELD from the web "Percentage Field": OPEN, CLOSE, DISTANCE, MOTION, FOG, WIDTH, SPACE, MEMORY, driven by
      Field X / Field Y (+ Wander). Default OFF. Presets, the Library and Undo never touch these new settings.
    * The six new parameters are host-automatable: smpMix smpTune smpLoop macroOn fieldX fieldY wander.
  NOT YET (next step): the on-screen panel for them. Until then they are reachable as host parameters / automation only.
  Not compiled here (no JUCE): the first GitHub run is the first compile of Processor changes.

WHAT EACH INTERFACE DOES NOW (tabs in the top bar, Alt+1..6)
  1 Silver      Faders + knobs: amp ADSR, filter ADSR faders, filter 1 on/env/cutoff, volume, reverb, chorus depth/rate,
                delay feedback, saturation drive, pitch/mod wheels, 29-key keyboard. Reverb/chorus/phaser/delay switches live.
  2 Browser     (Nexus 5 layout) preset browser + six live tabs: BROWSER (search, user presets), ARPEGGIO, MODULATION,
                EFFECTS, SEQUENCER (16 steps), PRESETS. Filter modifier, amp modifier (pan, ADSR), master filter,
                delay and reverb knobs, wheels, keyboard. Preset area details below.
  3 CustomTone  Reverb / chorus / phaser / delay panels (power buttons live), main gain/ADSR faders/tune/octave,
                filter Q + freq, LFO rate + depth, keyboard.
  4 Studio      Same layout as CustomTone with the "by Hazel Bandz" artwork.
  5 Motion      Envelope, LFO, sub (oct/fine), unison (detune/spread/voices), filter 1 + filter 2 (cutoff/res/drive/env),
                master volume. Quality/size live in the top bar.
  6 Traveler    Oscillator-style panel: fine tune, wave, unison, sub, filter 1/2, ADSR faders, detune/spread, master volume.
  Every interface edits the SAME parameters, so switching never changes the sound.

BROWSER (NEXUS 5) PRESET AREA - how it works
  Sources column: banks (Factory, Trinity 500 authored, Zensphere/Tranquillity/Space/Fantasy Native, Original Fantasy,
    Classic, PALACE and the other generated banks), Favorites, My Presets, History, your Bookmark folders.
  Categories column: the categories of the chosen source.    Presets column: 100 per page ("< Previous 100 / Next 100 >").
  Search box: type a word to search the whole category (first 20,000 presets, up to 200 hits); type a number to jump to that preset.
  Click a preset to load it. Star = favorite. My Presets: Save as / Delete / Import / Export (files in <AppData>/Trance/Presets).
  Mouse wheel over the preset name, < > buttons, or Left/Right arrows flip presets; Rnd = random generated preset; Undo/Redo.
  Library button (or the preset name) opens the full-screen NEXUS5-style library on any interface.
