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
    auto F = [&] (const char* id, const char* name, float lo, float hi, float def, float skew = 1.f)
    { p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi, 0.f, skew), def)); };

    F ("vol", "Volume", 0.f, 1.f, 0.7f);
    F ("atk", "Attack", 0.001f, 8.f, 0.01f, 0.35f);
    F ("dec", "Decay", 0.001f, 8.f, 0.4f, 0.35f);
    F ("sus", "Sustain", 0.f, 1.f, 0.7f);
    F ("rel", "Release", 0.001f, 8.f, 0.4f, 0.35f);
    F ("f1cut", "Filter 1 Cutoff", 20.f, 20000.f, 9000.f, 0.3f);
    F ("f1res", "Filter 1 Resonance", 0.f, 1.f, 0.2f);
    F ("f1drive", "Filter 1 Drive", 0.f, 1.f, 0.f);
    F ("f1env", "Filter 1 Env Mod", -1.f, 1.f, 0.3f);
    F ("f2cut", "Filter 2 Cutoff", 20.f, 20000.f, 18000.f, 0.3f);
    F ("f2res", "Filter 2 Resonance", 0.f, 1.f, 0.1f);
    F ("fine", "Fine Tune", -100.f, 100.f, 0.f);
    F ("detune", "Unison Detune", 0.f, 1.f, 0.25f);
    F ("spread", "Unison Spread", 0.f, 1.f, 0.5f);
    F ("lfoRate", "LFO Rate", 0.05f, 20.f, 0.5f, 0.4f);
    F ("lfoDepth", "LFO Depth", 0.f, 1.f, 0.f);
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "unison", 1 }, "Unison Voices", 1, 8, 3));
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "subOct", 1 }, "Sub Octave", -2, 0, -1));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "wave", 1 }, "Oscillator Wave",
                 StringArray { "Saw", "Square", "Triangle", "Sine" }, 0));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "quality", 1 }, "Quality", qualityNames(), 1));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "subOn", 1 }, "Sub On", true));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "f1On", 1 }, "Filter 1 On", true));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "f2On", 1 }, "Filter 2 On", false));
    return { p.begin(), p.end() };
}

TranceProcessor::TranceProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TRANCE", createLayout())
{
    auto g = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    pVol = g ("vol"); pAtk = g ("atk"); pDec = g ("dec"); pSus = g ("sus"); pRel = g ("rel");
    pF1Cut = g ("f1cut"); pF1Res = g ("f1res"); pF1Drive = g ("f1drive"); pF1Env = g ("f1env");
    pF2Cut = g ("f2cut"); pF2Res = g ("f2res"); pFine = g ("fine"); pDetune = g ("detune");
    pSpread = g ("spread"); pLfoRate = g ("lfoRate"); pLfoDepth = g ("lfoDepth"); pUnison = g ("unison");
    pWave = g ("wave"); pSubOct = g ("subOct"); pSubOn = g ("subOn"); pF1On = g ("f1On");
    pF2On = g ("f2On"); pQuality = g ("quality");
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
    params.vol = pVol->load(); params.atk = pAtk->load(); params.dec = pDec->load();
    params.sus = pSus->load(); params.rel = pRel->load();
    params.f1cut = pF1Cut->load(); params.f1res = pF1Res->load(); params.f1drive = pF1Drive->load();
    params.f1env = pF1Env->load(); params.f2cut = pF2Cut->load(); params.f2res = pF2Res->load();
    params.fine = pFine->load(); params.detune = pDetune->load(); params.spread = pSpread->load();
    params.lfoRate = pLfoRate->load(); params.lfoDepth = pLfoDepth->load();
    params.unison = (int) pUnison->load(); params.wave = (int) pWave->load(); params.subOct = (int) pSubOct->load();
    params.subOn = pSubOn->load() > 0.5f; params.f1On = pF1On->load() > 0.5f; params.f2On = pF2On->load() > 0.5f;
    quality = tr::qualityFor ((int) pQuality->load());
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

// ---- factory presets ------------------------------------------------------
namespace
{
struct PV { const char* id; float v; };
struct Preset { const char* name; std::vector<PV> v; };
const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p = {
        { "Tranquility", { {"wave",0},{"unison",4},{"detune",0.3f},{"spread",0.8f},{"atk",1.6f},{"dec",4.2f},{"sus",0.6f},{"rel",3.f},{"f1cut",1450},{"f1res",0.31f},{"f1env",0.2f},{"vol",0.6f} } },
        { "Glass Pad",   { {"wave",2},{"unison",6},{"detune",0.35f},{"spread",1.f},{"atk",0.8f},{"dec",2.f},{"sus",0.7f},{"rel",2.5f},{"f1cut",5000},{"f1res",0.15f},{"f1env",0.1f} } },
        { "Trance Lead", { {"wave",0},{"unison",7},{"detune",0.45f},{"spread",0.7f},{"atk",0.005f},{"dec",0.3f},{"sus",0.8f},{"rel",0.25f},{"f1cut",7000},{"f1res",0.3f},{"f1env",0.4f} } },
        { "Sub Bass",    { {"wave",3},{"unison",1},{"detune",0.f},{"spread",0.f},{"atk",0.003f},{"dec",0.4f},{"sus",0.9f},{"rel",0.15f},{"f1cut",900},{"f1res",0.1f},{"f1env",0.1f},{"subOn",1},{"subOct",-1} } },
        { "Soft Keys",   { {"wave",2},{"unison",2},{"detune",0.1f},{"spread",0.4f},{"atk",0.004f},{"dec",1.2f},{"sus",0.25f},{"rel",0.6f},{"f1cut",3500},{"f1res",0.1f},{"f1env",0.5f} } },
        { "Wide Saw",    { {"wave",0},{"unison",8},{"detune",0.6f},{"spread",1.f},{"atk",0.02f},{"dec",0.6f},{"sus",0.7f},{"rel",0.5f},{"f1cut",4500},{"f1res",0.2f},{"f1env",0.3f} } },
        { "Dream Bells", { {"wave",3},{"unison",3},{"detune",0.2f},{"spread",0.9f},{"atk",0.002f},{"dec",2.5f},{"sus",0.f},{"rel",2.f},{"f1cut",12000},{"f1res",0.05f},{"f1env",0.f} } },
        { "Hollow Pluck",{ {"wave",1},{"unison",3},{"detune",0.15f},{"spread",0.5f},{"atk",0.002f},{"dec",0.35f},{"sus",0.f},{"rel",0.3f},{"f1cut",2500},{"f1res",0.4f},{"f1env",0.8f} } },
    };
    return p;
}
}

int TranceProcessor::getNumPrograms() { return (int) presets().size(); }
const String TranceProcessor::getProgramName (int i) { return presets()[(size_t) jlimit (0, getNumPrograms() - 1, i)].name; }

void TranceProcessor::setCurrentProgram (int index)
{
    index = jlimit (0, getNumPrograms() - 1, index);
    currentProgram = index;
    // start from defaults so every preset is fully defined
    for (auto* prm : getParameters())
        if (auto* r = dynamic_cast<RangedAudioParameter*> (prm))
        {
            const String id = r->paramID;
            if (id == "quality") continue;                  // quality is a user setting, never part of a preset
            r->setValueNotifyingHost (r->getDefaultValue());
        }
    for (const auto& pv : presets()[(size_t) index].v)
        if (auto* r = apvts.getParameter (pv.id))
            r->setValueNotifyingHost (r->convertTo0to1 (pv.v));
}

void TranceProcessor::getStateInformation (MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void TranceProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto s = ValueTree::fromXml (*xml);
            apvts.replaceState (s);
            currentProgram = (int) s.getProperty ("program", 0);
        }
}

AudioProcessorEditor* TranceProcessor::createEditor() { return new TranceEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TranceProcessor(); }
