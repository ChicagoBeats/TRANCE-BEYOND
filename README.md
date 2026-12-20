# Trance (S1gns Of L1fe)
JUCE VST3 + Standalone synth. **Version 0.2:** the plugin now runs the real C++ engine (`Source/dsp/SynthCore.h` + `Fx.h`) behind 57 automatable parameters,
6 factory programs and saved state. The window is JUCE's generic parameter list (no custom skin yet). The Zensphere/Nexus/etc. interfaces and the preset banks
still live only in the browser prototype (`trance-preview.html`); porting them is not done.

**Not yet compiled by the author.** There is no JUCE in the authoring environment, so `Source/Plugin.cpp` has never been built; the first GitHub Actions run is its first
compile. If the build fails, send the Actions log. The engine glue (`Source/PluginEngine.h`) IS tested: `g++ -O2 -std=c++17 tests/engine_tests.cpp -o t && ./t`.

**Playing it:** MIDI in, stereo out. Pick a program (the host's preset list) or edit parameters. Supports pitch bend, sustain pedal, channel aftertouch, all-notes-off.
Mod wheel and poly aftertouch are not mapped. Parameter changes apply per host block (fast automation may zipper). Reports 15 samples of latency; 8 s tail.

**FL Studio 11:** it only hosts VST2. This project builds VST3 (and a Standalone .exe for testing without a host). A VST2 build needs the Steinberg VST2 SDK, which Steinberg no longer distributes.

## Build the Windows VST3 on GitHub (no local setup)
1. Create a new GitHub repository.
2. Upload everything in this folder (keep the .github/workflows folder).
3. Open the repo's Actions tab, run "Build VST3" (or it runs on push). Wait ~10-15 min. Two jobs run: `dsp-tests` (Linux, no JUCE) and `win` (the plugin).
4. Download the artifact "Trance-VST3-and-Standalone". Try `Standalone/Trance.exe` first (no DAW needed), then copy `Trance.vst3` to C:\Program Files\Common Files\VST3\ and rescan.

## Windows 7/8
Pinned to JUCE 6.1.6 with a static runtime, built on a current Windows runner. Not tested on Windows 7/8. If it fails to load there, send me the error.

---

## TRANCE interface suite (browser build)

Open `trance-preview.html` in Chrome or Edge. It starts in the interface suite; the original raw engine page is still there (**Engine view** button).

**Interfaces** (top bar, or `Alt+1` to `Alt+5`): 01 Zensphere, 02 Nexus 5, 03 Custom Tone (button **Skin A/B** switches the two looks), 04 Tranquility, 05 Traveler. The nav bar, Oct -/+, Hold, Panic and the proto-dot toggle are not part of the reference art; they were added so every interface can be reached and played.

**Playing**: every interface has a clickable/touch keyboard with glissando. Computer keys `A W S E D F T G Y H U J K O L P`, `Z`/`X` for octave, MIDI keyboards (Chrome/Edge), Pitch wheel (springs back, range set by Bend), Mod wheel (opens the filter), Hold (sustain latch), Mono legato, arpeggiator (Zensphere right panel, Nexus ARPEGGIO tab), 16-step sequencer (Nexus SEQUENCER, Tranquility SEQUENCE). `Esc` or Panic stops everything.

**Orange dots mark prototype controls** that are visible in the reference art but not yet connected to the sound engine (e.g. sidechain, random modulators, ENV 2-4, LFO 2-4, filter routing chips, layers, noise, glide, velocity curve, mod matrix). Everything else is wired to the real Web Audio engine. Toggle the dots with "Proto dots".

**Presets / samples**: Library (Sound banks, My presets with save/export/import JSON, Samples: load file, link folder, drag and drop). Custom Tone can also record the master output into the sample slot and mute the other oscillators (SAMPLE ONLY).

**Rebuild**: sources live in `web/` (core, shell, ifs1, ifs2, suite.css). After editing run `python3 tools/assemble.py` to inject them into `trance-preview.html`.

**Not in this update**: Universal Skin Lab (element picker, skin save/import), animation studio/layers, audio-reactive routing editor. Interface visuals are CSS/canvas recreations, not pixel copies of the reference images. The JUCE plugin in `Source/` is unchanged.


## PALACE bank (110,000 presets)
Bank selector -> "PALACE", or the PALACE button (bottom right) for search/filters/favorites/preview. Rebuild with `python3 tools/assemble.py`; validate with `node tools/palace_validate.js`. See `PALACE_PLAN.md` for scope and gaps.

## Interface (new)
The plugin window now shows the full Trance HTML interface (ui/ui.html) inside Microsoft Edge WebView2.
- Build needs the WebView2 NuGet package (the workflow installs it). Windows 7/8 users: install WebView2 Runtime v109.
- Keys and controls in the interface drive the C++ engine through ui/shim.js -> Source/Plugin.cpp (TranceProcessor::fromUi).
- Page audio is silenced; ALL sound comes from the C++ engine inside the DAW.
- Only controls the C++ engine has are connected (oscillators 1-2, unison, filter, envelopes, LFO->cutoff, chorus, delay, reverb, saturation, master).
  Other controls (oscillator 3, the other 17 effects, arp/seq sound, preset banks' extra parameters) are visible but silent until ported to C++.
- If WebView2 is missing, the window shows an install message.
