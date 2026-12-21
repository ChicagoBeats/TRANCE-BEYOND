#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "Skins.h"
#include "PresetBrowser.h"
#include "SkinBrowser.h"
#include <bitset>

// Draws only glow rings / pointers on top of the baked design art, and press overlays on the keys.
class ArtLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float sliderPos, float minPos, float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;
    juce::Slider::SliderLayout getSliderLayout (juce::Slider& s) override { juce::Slider::SliderLayout l; l.sliderBounds = s.getLocalBounds(); return l; }   // track = the whole hot-spot
};

class ArtKeyboard : public juce::Component, private juce::MidiKeyboardStateListener, private juce::AsyncUpdater, private juce::Timer
{
public:
    explicit ArtKeyboard (juce::MidiKeyboardState& s) : state (s) { setOpaque (false); }   // not listening until setLive (true)
    ~ArtKeyboard() override { state.removeListener (this); cancelPendingUpdate(); }
    void paint (juce::Graphics&) override;
    const juce::Image* art = nullptr;   // scaled skin, so the key itself can move
    juce::Point<int> origin;
    juce::Colour accent;
    void animate() { if (! isTimerRunning()) startTimerHz (60); }
    // live = glow follows incoming MIDI (an animation, off by default). Mouse and computer-keyboard presses always show.
    void setLive (bool on) { if (on == live) return; live = on; if (on) state.addListener (this); else { state.removeListener (this); cancelPendingUpdate(); } repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { press (e); }
    void mouseDrag (const juce::MouseEvent& e) override { press (e); }          // glissando: slide across keys
    void mouseUp (const juce::MouseEvent&) override { release(); repaint(); }
    static constexpr int firstNote = 24;                                 // C1; the last note follows from the artwork's key count
    std::function<int()> octaveShift;                                    // keyboard octave (-3..+3) set by Oct -/+ and Z / X
    const std::bitset<128>* computerNotes = nullptr;                     // notes currently held from the computer keyboard
    void setWhiteKeys (int n)
    {
        numWhite = juce::jmax (1, n); lastNote = firstNote; int w = 0;
        for (int note = firstNote; note < 127; ++note)
        {
            if (! isBlack (note)) { if (++w > numWhite) break; }
            lastNote = note;
        }
        if (isBlack (lastNote)) --lastNote;
    }

private:
    static bool isBlack (int note) { static const bool k[12] = { 0,1,0,1,0,0,1,0,1,0,1,0 }; return k[(note - firstNote) % 12]; }
    int shift() const { return octaveShift ? 12 * octaveShift() : 0; }
    juce::Rectangle<float> keyRect (int note) const;
    int noteAt (juce::Point<float> p) const;
    void press (const juce::MouseEvent& e);
    void release();
    void handleNoteOn (juce::MidiKeyboardState*, int, int, float) override { triggerAsyncUpdate(); }
    void handleNoteOff (juce::MidiKeyboardState*, int, int, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { animate(); }
    void timerCallback() override;
    bool isHeld (int n) const;
    float depth[128] {};
    juce::MidiKeyboardState& state;
    int down = -1, downSounding = -1, numWhite = 43, lastNote = 96;
    bool live = false;
};

class ArtFader : public juce::Slider
{
public:
    ArtFader() { setSliderStyle (Slider::LinearVertical); setTextBoxStyle (Slider::NoTextBox, false, 0, 0); setOpaque (false); }
};

class ArtKnob : public juce::Slider
{
public:
    ArtKnob();
};

class ArtToggle : public juce::ToggleButton
{
public:
    void paintButton (juce::Graphics&, bool, bool) override;
};

class HitArea : public juce::Component
{
public:
    std::function<void()> onClick;
    HitArea() { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick(); }
};

constexpr int kNumAnimations = 2;

class TranceEditor : public juce::AudioProcessorEditor, private juce::Timer, private juce::ChangeListener
{
public:
    explicit TranceEditor (TranceProcessor&);
    ~TranceEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed (const juce::KeyPress&) override;
    bool keyStateChanged (bool isKeyDown) override;
    void visibilityChanged() override { updateAnimations(); if (isShowing()) grabKeyboardFocus(); }
    void parentHierarchyChanged() override { updateAnimations(); }

private:
    // ---- top bar: interface tabs + preset header + performance controls (all drawn, hit-tested by item) ----
    enum Kind { kTab, kBtn, kPrev, kNext, kStar, kName, kLabel };
    struct Item { juce::Rectangle<int> r; Kind kind; juce::String text; std::function<void()> fn; bool on = false, enabled = true; };
    void layoutBar();
    void paintBar (juce::Graphics&);
    int  barHeight() const { return 64; }
    juce::Rectangle<int> barArea() const { return { 0, 0, getWidth(), barHeight() }; }
    juce::Rectangle<int> skinArea() const { return { 0, barHeight(), getWidth(), getHeight() - barHeight() }; }
    void toggleBrowser();
    void toggleFavorite();
    void refreshFavorite() { favOn = tr::UserLibrary::isFavorite (proc.currentId()); }
    void stepPreset (int dir) { proc.stepPreset (dir); }
    void changeOctave (int d) { proc.setOctave (proc.getOctave() + d); layoutBar(); repaint (barArea()); }

    void buildSkin();
    void setSkin (int idx);
    juce::Rectangle<int> scaledBox (const skins::Box& b) const { return scaled (b.x, b.y, b.w, b.h); }

    void timerCallback() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void loadAnimationFlags();
    void setAnimation (int index, bool on);
    bool animationRunning (int index) const;
    void updateAnimations();
    void onQualityChanged();
    void showOptionsMenu();
    void showQualityMenu();
    void showZoomMenu();
    void showHelp();
    void setQuality (int idx);
    void setZoom (int pct);
    juce::Rectangle<int> scaled (float x, float y, float w, float h) const;

    TranceProcessor& proc;
    ArtLookAndFeel lnf;
    juce::Image skin, bg;
    int skinIndex = 4;                       // 0..5 = Silver, Browser, CustomTone, Studio, Motion, Traveler
    juce::Colour nameFill { 0xff0a1226 };
    int zoomPct = 60;
    int activeTab = 0;                       // only the active tab's animations may run
    bool animOn[kNumAnimations] {};          // all off by default
    bool favOn = false;
    float wheelAcc = 0.f;
    std::unique_ptr<juce::ParameterAttachment> qualityAtt;

    juce::OwnedArray<ArtKnob> knobs;
    juce::OwnedArray<ArtFader> faders;
    juce::OwnedArray<juce::SliderParameterAttachment> knobAtt, faderAtt;
    juce::OwnedArray<ArtToggle> toggles;
    juce::OwnedArray<juce::ButtonParameterAttachment> toggleAtt;
    HitArea prevPreset, nextPreset;
    ArtKeyboard keyboard;
    PresetBrowser browser;
    SkinBrowser skinBrowser;
    ArtFader pitchWheel, modWheel;
    juce::OwnedArray<HitArea> artButtons;

    std::vector<Item> items;
    juce::Rectangle<int> readoutRect;
    juce::String readout;

    // computer keyboard: A W S E D F T G Y H U J K O L P play notes, Z / X change octave
    std::bitset<128> computerNotes;
    int keyNote[32] {};                      // the note each mapped key is currently sounding (0 = not down)
    bool zWasDown = false, xWasDown = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TranceEditor)
};
