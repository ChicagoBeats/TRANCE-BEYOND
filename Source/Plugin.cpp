// TRANCE VST3 / Standalone. Real DSP (SynthCore + FxChain) behind a full parameter set, factory programs and state saving.
// NOTE: written against JUCE 6.1.6 and NOT yet compiled by the author (no JUCE in the authoring sandbox); the DSP/glue it calls
// (Source/PluginEngine.h) is unit-tested with plain g++. The first GitHub Actions run is the first real compile.
#include <JuceHeader.h>
#include "PluginEngine.h"
// explicit using-declarations only: JUCE has its own Reverb/Random/etc., so no blanket `using namespace trance`
using trance::Engine; using trance::Kind; using trance::Spec; using trance::kNumParams;
using trance::specs; using trance::programs; using trance::programValues;

class TranceProcessor : public juce::AudioProcessor {
public:
  TranceProcessor()
    : AudioProcessor(BusesProperties().withOutput("Out", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "TRANCE", createLayout()) {
    for (int i = 0; i < kNumParams; ++i) raw[i] = apvts.getRawParameterValue(specs()[i].id);
  }

  static juce::AudioProcessorValueTreeState::ParameterLayout createLayout() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> v;
    for (int i = 0; i < kNumParams; ++i) {
      const Spec& s = specs()[i];
      switch (s.kind) {
        case Kind::Choice:
          v.push_back(std::make_unique<juce::AudioParameterChoice>(s.id, s.name, juce::StringArray::fromTokens(s.choices, "|", ""), (int)s.def)); break;
        case Kind::Bool:
          v.push_back(std::make_unique<juce::AudioParameterBool>(s.id, s.name, s.def > .5f)); break;
        case Kind::Int:
          v.push_back(std::make_unique<juce::AudioParameterInt>(s.id, s.name, (int)s.mn, (int)s.mx, (int)s.def)); break;
        case Kind::Float: {
          juce::NormalisableRange<float> r(s.mn, s.mx);
          if (s.centre > 0.f) r.setSkewForCentre(s.centre);
          v.push_back(std::make_unique<juce::AudioParameterFloat>(s.id, s.name, r, s.def)); break; }
      }
    }
    return { v.begin(), v.end() };
  }

  void prepareToPlay(double sr, int) override { engine.prepare(sr); setLatencySamples(engine.latency()); }
  void releaseResources() override {}

  void processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer& midi) override {
    juce::ScopedNoDenormals noDenormals;
    const int n = b.getNumSamples();
    b.clear();
    if (b.getNumChannels() < 2) return;
    float vals[kNumParams];
    for (int i = 0; i < kNumParams; ++i) vals[i] = raw[i]->load();
    engine.setParams(vals);
    float* L = b.getWritePointer(0); float* R = b.getWritePointer(1);
    int pos = 0;
    for (const auto metadata : midi) {
      const auto msg = metadata.getMessage();
      const int at = juce::jlimit(0, n, metadata.samplePosition);
      if (at > pos) { engine.render(L + pos, R + pos, at - pos); pos = at; }
      if (msg.isNoteOn()) engine.noteOn(msg.getNoteNumber(), msg.getFloatVelocity());
      else if (msg.isNoteOff()) engine.noteOff(msg.getNoteNumber());
      else if (msg.isPitchWheel()) engine.pitchBend((msg.getPitchWheelValue() - 8192) / 8192.f);
      else if (msg.isSustainPedalOn()) engine.sustain(true);
      else if (msg.isSustainPedalOff()) engine.sustain(false);
      else if (msg.isChannelPressure()) engine.pressure(msg.getChannelPressureValue() / 127.f);
      else if (msg.isAllNotesOff()) engine.allNotesOff();
      else if (msg.isAllSoundOff()) engine.allSoundOff();
    }
    if (pos < n) engine.render(L + pos, R + pos, n - pos);
    engine.finish(L, R, n);
  }

  juce::AudioProcessorEditor* createEditor() override { return new juce::GenericAudioProcessorEditor(*this); }   // lists every parameter; custom UI not built yet
  bool hasEditor() const override { return true; }
  bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
  const juce::String getName() const override { return "Trance"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 8.0; }   // reverb / tape-delay tail

  int getNumPrograms() override { return (int)programs().size(); }
  int getCurrentProgram() override { return currentProgram; }
  void setCurrentProgram(int idx) override {
    if (idx < 0 || idx >= getNumPrograms()) return;
    currentProgram = idx;
    float v[kNumParams]; programValues(idx, v);
    for (int i = 0; i < kNumParams; ++i)
      if (auto* p = apvts.getParameter(specs()[i].id)) p->setValueNotifyingHost(p->convertTo0to1(v[i]));
  }
  const juce::String getProgramName(int idx) override { return (idx >= 0 && idx < getNumPrograms()) ? juce::String(programs()[(size_t)idx].name) : juce::String(); }
  void changeProgramName(int, const juce::String&) override {}

  void getStateInformation(juce::MemoryBlock& dest) override {
    auto state = apvts.copyState(); state.setProperty("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary(*xml, dest);
  }
  void setStateInformation(const void* data, int size) override {
    if (auto xml = getXmlFromBinary(data, size))
      if (xml->hasTagName(apvts.state.getType())) { auto s = juce::ValueTree::fromXml(*xml); currentProgram = (int)s.getProperty("program", 0); apvts.replaceState(s); }
  }

private:
  juce::AudioProcessorValueTreeState apvts;
  std::atomic<float>* raw[kNumParams] = {};
  Engine engine;
  int currentProgram = 0;
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TranceProcessor)
};

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TranceProcessor(); }
