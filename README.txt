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
