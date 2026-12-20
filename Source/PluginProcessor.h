#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "TranceEngine.h"
#include "Presets.h"

class TranceProcessor : public juce::AudioProcessor, private juce::AsyncUpdater
{
public:
    TranceProcessor();
    ~TranceProcessor() override { cancelPendingUpdate(); }

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Trance"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram.load(); }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static const juce::StringArray& qualityNames();

    juce::AudioProcessorValueTreeState apvts;
    juce::ChangeBroadcaster presetBroadcaster;   // fires (on the message thread) when the preset / state changes
    juce::MidiKeyboardState keyboardState;
    std::atomic<int>   activeVoices { 0 };
    std::atomic<float> cpuLoad { 0.f };

private:
    void readParams();
    void applyProgram (int index);
    void handleAsyncUpdate() override { applyProgram (pendingProgram.load()); }
    void handleMidi (const juce::MidiMessage&);

    tr::Engine engine;
    tr::Params params;
    tr::Quality quality = tr::qualityFor (1);
    juce::Reverb reverb;
    double sampleRateHz = 44100.0;
    std::atomic<int> currentProgram { 0 }, pendingProgram { 0 };

    std::atomic<float>* raw[tr::kNumParams] {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TranceProcessor)
};
