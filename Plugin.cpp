#include <JuceHeader.h>
struct Sound : juce::SynthesiserSound { bool appliesToNote(int) override { return true; } bool appliesToChannel(int) override { return true; } };
struct Voice : juce::SynthesiserVoice {
  double ph = 0, inc = 0; float lvl = 0; juce::ADSR env;
  bool canPlaySound(juce::SynthesiserSound* s) override { return dynamic_cast<Sound*>(s) != nullptr; }
  void startNote(int n, float v, juce::SynthesiserSound*, int) override {
    inc = juce::MidiMessage::getMidiNoteInHertz(n) / getSampleRate(); lvl = v;
    env.setSampleRate(getSampleRate()); env.setParameters({ .01f, .2f, .8f, .5f }); env.noteOn(); }
  void stopNote(float, bool ok) override { env.noteOff(); if (!ok || !env.isActive()) clearCurrentNote(); }
  void pitchWheelMoved(int) override {} void controllerMoved(int, int) override {}
  void renderNextBlock(juce::AudioBuffer<float>& b, int s, int n) override {
    for (int i = s; i < s + n; ++i) {
      if (!env.isActive()) { clearCurrentNote(); break; }
      float x = (float)(2 * ph - 1) * lvl * env.getNextSample() * .3f; ph += inc; if (ph >= 1) ph -= 1;
      for (int c = 0; c < b.getNumChannels(); ++c) b.addSample(c, i, x); } }
};
class Proc : public juce::AudioProcessor {
public:
  Proc() : AudioProcessor(BusesProperties().withOutput("Out", juce::AudioChannelSet::stereo(), true)) { syn.addSound(new Sound); for (int i = 0; i < 16; ++i) syn.addVoice(new Voice); }
  void prepareToPlay(double sr, int) override { syn.setCurrentPlaybackSampleRate(sr); }
  void releaseResources() override {}
  void processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer& m) override { b.clear(); syn.renderNextBlock(b, m, 0, b.getNumSamples()); }
  juce::AudioProcessorEditor* createEditor() override { return new juce::GenericAudioProcessorEditor(*this); }
  bool hasEditor() const override { return true; }
  bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono(); }
  const juce::String getName() const override { return "Trance"; }
  bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 0; }
  int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {} const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String&) override {}
  void getStateInformation(juce::MemoryBlock&) override {} void setStateInformation(const void*, int) override {}
private: juce::Synthesiser syn;
};
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Proc(); }
