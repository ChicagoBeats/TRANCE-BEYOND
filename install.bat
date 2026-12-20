@echo off
rem Installs the Trance VST3 plugin for your DAW. Run as Administrator (right-click > Run as administrator).
set DEST=%CommonProgramFiles%\VST3
if not exist "%DEST%" mkdir "%DEST%"
xcopy /E /I /Y "%~dp0VST3\Trance.vst3" "%DEST%\Trance.vst3"
echo.
echo Installed to %DEST%\Trance.vst3
echo Standalone version: %~dp0Standalone\Trance.exe  (separate file, run it directly)
pause
