#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

const StringArray& TranceProcessor::qualityNames()
{
    static const StringArray n { "Low (lightest)", "Medium", "High", "Ultra" };
    return n;
}

AudioProcessorValueTreeState::ParameterLayout TranceProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    const StringArray waves { "Saw", "Square", "Triangle", "Sine" };
    for (const auto& s : tr::kSpecs)
    {
        const ParameterID id { s.id, 1 };
        switch (s.kind)
        {
            case tr::kFloat:  p.push_back (std::make_unique<AudioParameterFloat> (id, s.name, NormalisableRange<float> (s.lo, s.hi, 0.f, s.skew), s.def)); break;
            case tr::kInt:    p.push_back (std::make_unique<AudioParameterInt> (id, s.name, (int) s.lo, (int) s.hi, (int) s.def)); break;
            case tr::kChoice: p.push_back (std::make_unique<AudioParameterChoice> (id, s.name, String (s.id) == "quality" ? qualityNames() : waves, (int) s.def)); break;
            case tr::kBool:   p.push_back (std::make_unique<AudioParameterBool> (id, s.name, s.def > 0.5f)); break;
        }
    }
    return { p.begin(), p.end() };
}

TranceProcessor::TranceProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TRANCE", createLayout())
{
    for (int i = 0; i < tr::kNumParams; ++i)
        raw[i] = apvts.getRawParameterValue (tr::kSpecs[i].id);
}

void TranceProcessor::prepareToPlay (double sr, int)
{
    sampleRateHz = sr;
    engine.prepare (sr);
    reverb.reset();
    reverb.setSampleRate (sr);
}

bool TranceProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == AudioChannelSet::stereo();
}

void TranceProcessor::readParams()
{
    float v[tr::kNumParams];
    for (int i = 0; i < tr::kNumParams; ++i) v[i] = raw[i] != nullptr ? raw[i]->load() : tr::kSpecs[i].def;
    params = tr::makeParams (v);          // clamps + sanitises every value before it reaches the engine
    quality = tr::makeQuality (v);
    engine.setParams (params, quality);
}

void TranceProcessor::handleMidi (const MidiMessage& m)
{
    if (m.isNoteOn())                     engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())               engine.noteOff (m.getNoteNumber());
    else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    else if (m.isPitchWheel())            engine.pitchBend (((float) m.getPitchWheelValue() - 8192.f) / 8192.f * 2.f);
}

void TranceProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const auto t0 = Time::getHighResolutionTicks();
    const int n = buffer.getNumSamples();
    buffer.clear();
    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    readParams();

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : buffer.getWritePointer (0);
    int pos = 0;
    for (const auto meta : midi)
    {
        const int at = jlimit (pos, n, meta.samplePosition);
        if (at > pos) engine.render (L + pos, R + pos, at - pos);
        pos = at;
        handleMidi (meta.getMessage());
    }
    if (n > pos) engine.render (L + pos, R + pos, n - pos);

    if (quality.reverb && buffer.getNumChannels() > 1)
    {
        Reverb::Parameters rp; rp.roomSize = 0.6f; rp.damping = 0.5f; rp.wetLevel = 0.16f; rp.dryLevel = 0.9f; rp.width = 1.f;
        reverb.setParameters (rp);
        reverb.processStereo (L, R, n);
    }

    activeVoices.store (engine.activeVoices());
    const double used = (double) (Time::getHighResolutionTicks() - t0) / (double) Time::getHighResolutionTicksPerSecond();
    const float load = (float) (used / ((double) n / sampleRateHz));
    cpuLoad.store (cpuLoad.load() * 0.9f + load * 0.1f);
}

// ---- factory presets (table lives in Presets.h) -------------------------
int TranceProcessor::getNumPrograms() { return (int) tr::presets().size(); }

const String TranceProcessor::getProgramName (int i)
{
    return tr::presets()[(size_t) jlimit (0, getNumPrograms() - 1, i)].name;
}

void TranceProcessor::setCurrentProgram (int index)
{
    index = jlimit (0, getNumPrograms() - 1, index);
    currentProgram.store (index);

    // Parameter changes must happen on the message thread. Hosts sometimes call this from another
    // thread; applying ~20 parameter changes there is a classic cause of DAW crashes.
    auto* mm = MessageManager::getInstanceWithoutCreating();
    if (mm == nullptr || mm->isThisTheMessageThread())
        applyProgram (index);
    else
    {
        pendingProgram.store (index);
        triggerAsyncUpdate();
    }
}

void TranceProcessor::applyProgram (int index)
{
    index = jlimit (0, getNumPrograms() - 1, index);
    float target[tr::kNumParams];
    tr::presetTargets (tr::presets()[(size_t) index], target);   // one write per parameter, no default-then-preset double jump

    for (int i = 0; i < tr::kNumParams; ++i)
    {
        if (i == tr::pQuality) continue;                           // quality is a user setting, never part of a preset
        if (auto* r = apvts.getParameter (tr::kSpecs[i].id))
            r->setValueNotifyingHost (r->convertTo0to1 (target[i]));
    }
    presetBroadcaster.sendChangeMessage();
}

void TranceProcessor::getStateInformation (MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram.load(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void TranceProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto s = ValueTree::fromXml (*xml);
            apvts.replaceState (s);
            currentProgram.store (jlimit (0, getNumPrograms() - 1, (int) s.getProperty ("program", 0)));
            presetBroadcaster.sendChangeMessage();
        }
}

AudioProcessorEditor* TranceProcessor::createEditor() { return new TranceEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TranceProcessor(); }
