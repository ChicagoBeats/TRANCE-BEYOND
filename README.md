# Trance Standalone (full interface)
A native Windows window that runs the full Trance HTML synth (Trance.html) through Microsoft Edge WebView2.
Same look, presets, effects and sound as the browser version.

Build: upload this folder to GitHub, run Actions > "Build Trance Standalone", download artifact Trance-Standalone
(or Trance-Standalone-Win7). Keep Trance.exe and Trance.html in the same folder.

Windows 7/8: install the Microsoft Edge WebView2 Runtime v109 (last version for 7/8). If it is missing, Trance.exe opens Trance.html in your browser instead.
Audio plays through the Windows output device. This is NOT a VST3 (a VST3 needs the engine in C++).
