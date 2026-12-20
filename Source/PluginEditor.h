#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

// Draws only glow rings / pointers on top of the baked design art, and press overlays on the keys.
class ArtLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
};

class ArtKeyboard : public juce::Component, private juce::MidiKeyboardStateListener, private juce::AsyncUpdater
{
public:
    explicit ArtKeyboard (juce::MidiKeyboardState& s) : state (s) { setOpaque (false); }   // not listening until setLive (true)
    ~ArtKeyboard() override { state.removeListener (this); cancelPendingUpdate(); }
    void paint (juce::Graphics&) override;
    // live = glow follows incoming MIDI (an animation, off by default). Mouse presses always show.
    void setLive (bool on) { if (on == live) return; live = on; if (on) state.addListener (this); else { state.removeListener (this); cancelPendingUpdate(); } repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { press (e); }
    void mouseDrag (const juce::MouseEvent& e) override { press (e); }
    void mouseUp (const juce::MouseEvent&) override { release(); repaint(); }
    static constexpr int firstNote = 24, lastNote = 96, numWhite = 43;   // C1..C7, matches the artwork

private:
    static bool isBlack (int note) { static const bool k[12] = { 0,1,0,1,0,0,1,0,1,0,1,0 }; return k[(note - firstNote) % 12]; }
    juce::Rectangle<float> keyRect (int note) const;
    int noteAt (juce::Point<float> p) const;
    void press (const juce::MouseEvent& e);
    void release();
    void handleNoteOn (juce::MidiKeyboardState*, int, int, float) override { triggerAsyncUpdate(); }
    void handleNoteOff (juce::MidiKeyboardState*, int, int, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { repaint(); }
    juce::MidiKeyboardState& state;
    int down = -1;
    bool live = false;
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
    void visibilityChanged() override { updateAnimations(); }
    void parentHierarchyChanged() override { updateAnimations(); }

private:
    struct KnobSpec { const char* id; float cx, cy, r; };
    struct ToggleSpec { const char* id; float cx, cy, r; };

    void timerCallback() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void loadAnimationFlags();
    void setAnimation (int index, bool on);
    bool animationRunning (int index) const;
    void updateAnimations();
    void onQualityChanged();
    juce::Rectangle<int> barArea() const;
    void showOptionsMenu();
    void showQualityMenu();
    void showZoomMenu();
    void setQuality (int idx);
    void setZoom (int pct);
    void stepPreset (int dir);
    void paintBar (juce::Graphics&);
    juce::Rectangle<int> scaled (float x, float y, float w, float h) const;

    TranceProcessor& proc;
    ArtLookAndFeel lnf;
    juce::Image skin, bg;
    int zoomPct = 60;
    int activeTab = 0;                       // only the active tab's animations may run
    bool animOn[kNumAnimations] {};          // all off by default
    std::unique_ptr<juce::ParameterAttachment> qualityAtt;

    juce::OwnedArray<ArtKnob> knobs;
    juce::OwnedArray<juce::SliderParameterAttachment> knobAtt;
    juce::OwnedArray<ArtToggle> toggles;
    juce::OwnedArray<juce::ButtonParameterAttachment> toggleAtt;
    HitArea prevPreset, nextPreset;
    ArtKeyboard keyboard;

    juce::Rectangle<int> optionsRect, qualityRect, zoomRect;
    juce::String readout;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TranceEditor)
};
