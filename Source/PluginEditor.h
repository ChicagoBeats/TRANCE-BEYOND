#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

// Draws only glow rings / pointers on top of the baked design art, and press overlays on the keys.
class ArtLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawWhiteNote (juce::MidiKeyboardComponent&, juce::Graphics&, int midiNoteNumber, juce::Rectangle<float> area, bool isDown, bool isOver,
                        juce::Colour lineColour, juce::Colour textColour) override;
    void drawBlackNote (juce::MidiKeyboardComponent&, juce::Graphics&, int midiNoteNumber, juce::Rectangle<float> area, bool isDown, bool isOver,
                        juce::Colour noteFillColour) override;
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

class TranceEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TranceEditor (TranceProcessor&);
    ~TranceEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    struct KnobSpec { const char* id; float cx, cy, r; };
    struct ToggleSpec { const char* id; float cx, cy, r; };

    void timerCallback() override;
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
    int lastQuality = -1, lastProgram = -1;

    juce::OwnedArray<ArtKnob> knobs;
    juce::OwnedArray<juce::SliderParameterAttachment> knobAtt;
    juce::OwnedArray<ArtToggle> toggles;
    juce::OwnedArray<juce::ButtonParameterAttachment> toggleAtt;
    HitArea prevPreset, nextPreset;
    juce::MidiKeyboardComponent keyboard;

    juce::Rectangle<int> optionsRect, qualityRect, zoomRect;
    juce::String readout;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TranceEditor)
};
