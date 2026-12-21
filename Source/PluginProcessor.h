#pragma once
#include "FxRack.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include "TranceEngine.h"
#include "Banks.h"
#include "Perform.h"
#include "Macros.h"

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

    // Host program list = Factory + Trinity banks (the generated banks are browsed from the plugin's Library).
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static const juce::StringArray& qualityNames();

    // ---- preset navigation (message thread) ----
    tr::Ref currentRef() const { return tr::clampRef (unpackRef (curRef.load())); }
    bool    currentIsUser() const { return userName.isNotEmpty(); }
    juce::String currentName() const { return userName.isNotEmpty() ? userName : juce::String (tr::presetName (currentRef())); }
    juce::String currentCategory() const;
    juce::String currentId() const { return userName.isNotEmpty() ? "u:" + userName : juce::String (tr::refId (currentRef())); }
    void loadRef (tr::Ref r, bool recordUndo = true);
    bool loadUser (const juce::String& name, bool recordUndo = true);
    void stepPreset (int dir);
    void randomPreset();                      // the dice: a fresh preset from the generated banks
    bool saveUser (const juce::String& name); // snapshot of the current sound -> My Presets

    // ---- undo / redo of parameter + preset changes (message thread) ----
    void beginEdit();                          // call just before the user starts changing something
    void undo();
    void redo();
    bool canUndo() const { return ! undoStack.empty(); }
    bool canRedo() const { return ! redoStack.empty(); }

    // ---- blend: one-shot sampler + macro field (message thread) ----
    bool loadSample (const juce::File& f);
    void clearSample();
    void auditionStart() { keyboardState.noteOn (1, 60, 0.8f); }
    void auditionStop()  { keyboardState.allNotesOff (1); }
    std::vector<float> sampleThumb;            // 400 normalised peaks for drawing
    juce::String sampleName, samplePath;
    std::atomic<float> liveX { 0.5f }, liveY { 0.5f };   // where the macro field point really is (moves while WANDER runs)

    // ---- performance controls ----
    void setHold (bool on);
    bool isHold() const { return hold.load(); }
    void panic();
    int  getOctave() const { return octave.load(); }
    void setOctave (int o) { octave.store (juce::jlimit (-3, 3, o)); apvts.state.setProperty ("oct", octave.load(), nullptr); }

    juce::AudioProcessorValueTreeState apvts;
    juce::ChangeBroadcaster presetBroadcaster;   // fires (on the message thread) when the preset / state changes
    juce::MidiKeyboardState keyboardState;
    std::atomic<int>   activeVoices { 0 };
    std::atomic<float> cpuLoad { 0.f };

private:
    using Snapshot = std::array<float, tr::kNumParams>;
    static long long packRef (tr::Ref r) { return ((long long) r.bank << 48) | ((long long) r.cat << 32) | r.idx; }
    static tr::Ref unpackRef (long long p) { return { (int) (p >> 48), (int) ((p >> 32) & 0xffff), (int) (p & 0xffffffff) }; }
    Snapshot snapshot() const;
    void applyValues (const float* v);         // writes every parameter except quality
    void restore (const Snapshot&);
    void pushUndoSnapshot();
    int  programToRef (int program, tr::Ref& out) const;

    void readParams();
    void handleAsyncUpdate() override;
    void handleMidi (const juce::MidiMessage&);

    tr::Engine engine;
    tr::Params params;
    tr::Quality quality = tr::qualityFor (1);
    juce::Reverb reverb;
    tr::FxRack fx;
    tr::MacroFx mfx;
    float wanderT = 0.f; int blockN = 0;
    std::vector<std::shared_ptr<const tr::Sample>> retired;   // old samples stay alive so the audio thread never frees memory
    void updateMacros (const float* v);
public:
    tr::Performer performer;
private:
    void renderSpan (float* L, float* R, int n);
    float lastBend = 0.f;
public:
    std::atomic<float> wheelBend { 0.f }, wheelMod { 0.f };
private:
    double sampleRateHz = 44100.0;
    std::atomic<long long> curRef { 0 }, pendingProgram { -1 };
    juce::String userName;                      // non-empty while a My Presets sound is loaded
    std::vector<Snapshot> undoStack, redoStack;

    std::atomic<bool> hold { false }, panicFlag { false }, releaseHeldFlag { false };
    std::atomic<int> octave { 0 };
    bool heldNotes[128] {};                     // audio thread only

    std::atomic<float>* raw[tr::kNumParams] {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TranceProcessor)
};
