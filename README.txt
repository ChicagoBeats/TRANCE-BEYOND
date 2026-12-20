TRANCE - native JUCE synth (no WebView2, no browser)

Build: push this folder to a GitHub repo -> Actions -> "Build Trance (Windows)" -> download artifact.
Artifact has VST3\Trance.vst3, Standalone\Trance.exe, install.bat.
install.bat copies the VST3 to C:\Program Files\Common Files\VST3 (the standard VST3 folder).

Options bar (new strip above the design):  Options menu | Quality | Size | live Voices/CPU readout.
Quality:  Low = 4 voices, 2 unison, reverb off, UI redraws 4x/sec
          Medium = 8 voices, 4 unison     High = 16 voices, 6 unison     Ultra = 32 voices, 8 unison
Quality is saved with your project and is not changed by presets.

engine test (any PC with g++):  g++ -O2 -std=c++17 tools/engine_test.cpp -o engine_test && ./engine_test
