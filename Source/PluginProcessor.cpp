#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "UserLibrary.h"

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
    fx.prepare (sr);
    performer.prepare (sr, engine);
    std::fill (std::begin (heldNotes), std::end (heldNotes), false);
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
    updateMacros (v);
    params.macCut = mfx.cutMul; params.macRes = mfx.resMul; params.macDet = mfx.detMul; params.macMotion = mfx.motion;
    params.lfoDepth = jmax (params.lfoDepth, wheelMod.load());
    engine.setParams (params, quality);
    auto v_ = [&v] (int i) { return tr::clampParam (i, v[i]); };
    performer.set ({ v_ (tr::pArpOn) > 0.5f, v_ (tr::pArpHold) > 0.5f, v_ (tr::pSeqOn) > 0.5f, roundToInt (v_ (tr::pArpRate)),
                     roundToInt (v_ (tr::pArpPat)), roundToInt (v_ (tr::pArpOct)), v_ (tr::pArpGate), v_ (tr::pBpm) }, engine);
    const float wb = wheelBend.load();
    if (wb != lastBend) { engine.pitchBend (wb * 2.f); lastBend = wb; }
}

// Hold = sustain latch: note-offs are remembered instead of sent, and released when Hold is switched off.
void TranceProcessor::updateMacros (const float* v)
{
    mfx = tr::MacroFx {};
    if (v[tr::pMacroOn] < 0.5f) return;
    float x = v[tr::pFieldX], y = v[tr::pFieldY];
    if (v[tr::pWander] > 0.5f)
    {
        wanderT += 0.4f * (float) blockN / (float) sampleRateHz;          // same drift as the web WANDER button
        x = 0.5f + 0.45f * std::sin (wanderT * 0.7f + 3.f); y = 0.5f + 0.45f * std::sin (wanderT * 1.1f);
    }
    liveX.store (x); liveY.store (y);
    mfx = tr::macroEffect (tr::macroField (x, y));
}

void TranceProcessor::handleMidi (const MidiMessage& m)
{
    if (m.isNoteOn())
    {
        heldNotes[m.getNoteNumber() & 127] = false;
        if (! performer.noteOn (m.getNoteNumber(), m.getFloatVelocity()))
            engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
    }
    else if (m.isNoteOff())
    {
        if (performer.noteOff (m.getNoteNumber(), engine, hold.load())) {}
        else if (hold.load()) heldNotes[m.getNoteNumber() & 127] = true;
        else             engine.noteOff (m.getNoteNumber());
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff()) { performer.reset (engine); engine.allNotesOff(); std::fill (std::begin (heldNotes), std::end (heldNotes), false); }
    else if (m.isPitchWheel())            engine.pitchBend (((float) m.getPitchWheelValue() - 8192.f) / 8192.f * 2.f);
}

void TranceProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const auto t0 = Time::getHighResolutionTicks();
    const int n = buffer.getNumSamples();
    buffer.clear();

    if (panicFlag.exchange (false))
    {
        performer.reset (engine);
        engine.allNotesOff();
        std::fill (std::begin (heldNotes), std::end (heldNotes), false);
    }
    if (releaseHeldFlag.exchange (false))
    {
        performer.releaseLatched (engine);
        for (int k = 0; k < 128; ++k)
            if (heldNotes[k]) { engine.noteOff (k); heldNotes[k] = false; }
    }

    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    blockN = n;
    readParams();

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : buffer.getWritePointer (0);
    int pos = 0;
    for (const auto meta : midi)
    {
        const int at = jlimit (pos, n, meta.samplePosition);
        if (at > pos) renderSpan (L + pos, R + pos, at - pos);
        pos = at;
        handleMidi (meta.getMessage());
    }
    if (n > pos) renderSpan (L + pos, R + pos, n - pos);

    auto val = [this] (int i) { return raw[i]->load(); };
    auto on = [&] (int sw, int mix) { return val (sw) > 0.5f ? val (mix) : 0.f; };
    fx.process (L, R, n, { on (tr::pChOn, tr::pChMix), val (tr::pChRate), val (tr::pChWidth), on (tr::pPhOn, tr::pPhMix), val (tr::pPhFreq), val (tr::pPhFeed),
                           on (tr::pDlyOn, tr::pDlyMix) * mfx.dlyMixMul, val (tr::pDlyTime) * mfx.dlyTimeMul, jmin (0.92f, val (tr::pDlyFeed) * mfx.dlyFeedMul), val (tr::pPan),
                           val (tr::pDist), val (tr::pCrush), val (tr::pRing), val (tr::pTrem), val (tr::pAutoPan), val (tr::pFlange) });

    const float rv = (raw[tr::pReverb] != nullptr ? raw[tr::pReverb]->load() : 0.16f) * mfx.reverbMul;
    if (quality.reverb && val (tr::pRvOn) > 0.5f && rv > 0.002f && buffer.getNumChannels() > 1)
    {
        Reverb::Parameters rp; rp.roomSize = val (tr::pRvSize); rp.damping = 0.5f; rp.wetLevel = jlimit (0.f, 0.6f, rv); rp.dryLevel = 0.9f; rp.width = val (tr::pRvWidth);
        reverb.setParameters (rp);
        reverb.processStereo (L, R, n);
    }

    activeVoices.store (engine.activeVoices());
    const double used = (double) (Time::getHighResolutionTicks() - t0) / (double) Time::getHighResolutionTicksPerSecond();
    const float load = (float) (used / ((double) n / sampleRateHz));
    cpuLoad.store (cpuLoad.load() * 0.9f + load * 0.1f);
}

void TranceProcessor::renderSpan (float* L, float* R, int n)
{
    for (int done = 0; done < n;)
    {
        const int step = performer.process (engine, n - done);
        engine.render (L + done, R + done, step);
        performer.advance (step);
        done += step;
    }
}

// ---------------------------------------------------------------- performance controls
void TranceProcessor::setHold (bool on)
{
    const bool was = hold.exchange (on);
    if (was && ! on) releaseHeldFlag.store (true);
}

void TranceProcessor::panic()
{
    keyboardState.allNotesOff (0);
    hold.store (false);
    if (auto* p = apvts.getParameter ("seqOn")) p->setValueNotifyingHost (0.f);
    panicFlag.store (true);
}

// ---------------------------------------------------------------- presets, banks, undo
int TranceProcessor::getNumPrograms() { return tr::bankTotal (tr::bFactory) + tr::bankTotal (tr::bTrinity); }

// host program number <-> Ref (Factory first, then Trinity department by department)
int TranceProcessor::programToRef (int program, tr::Ref& out) const
{
    program = jlimit (0, tr::bankTotal (tr::bFactory) + tr::bankTotal (tr::bTrinity) - 1, program);
    const int nf = tr::bankTotal (tr::bFactory);
    if (program < nf) { out = { tr::bFactory, 0, program }; return program; }
    int k = program - nf;
    for (int c = 0; c < tr::numCategories (tr::bTrinity); ++c)
    {
        if (k < tr::count (tr::bTrinity, c)) { out = { tr::bTrinity, c, k }; return program; }
        k -= tr::count (tr::bTrinity, c);
    }
    out = { tr::bFactory, 0, 0 }; return 0;
}

int TranceProcessor::getCurrentProgram()
{
    const auto r = currentRef();
    if (r.bank == tr::bFactory) return r.idx;
    if (r.bank == tr::bTrinity)
    {
        int k = tr::bankTotal (tr::bFactory);
        for (int c = 0; c < r.cat; ++c) k += tr::count (tr::bTrinity, c);
        return k + r.idx;
    }
    return 0;
}

const String TranceProcessor::getProgramName (int i)
{
    tr::Ref r; programToRef (i, r);
    return String (tr::presetName (r));
}

String TranceProcessor::currentCategory() const
{
    if (userName.isNotEmpty()) return "My Presets";
    const auto r = currentRef();
    return String (tr::bankName (r.bank)) + (r.bank == tr::bFactory ? "" : " / " + String (tr::categoryName (r.bank, r.cat)));
}

void TranceProcessor::setCurrentProgram (int index)
{
    // Hosts sometimes call this from another thread; parameter changes belong on the message thread.
    auto* mm = MessageManager::getInstanceWithoutCreating();
    if (mm == nullptr || mm->isThisTheMessageThread())
    {
        tr::Ref r; programToRef (index, r);
        loadRef (r);
    }
    else
    {
        pendingProgram.store (index);
        triggerAsyncUpdate();
    }
}

void TranceProcessor::handleAsyncUpdate()
{
    const int p = pendingProgram.exchange (-1);
    if (p >= 0) { tr::Ref r; programToRef (p, r); loadRef (r); }
}

TranceProcessor::Snapshot TranceProcessor::snapshot() const
{
    Snapshot s;
    for (int i = 0; i < tr::kNumParams; ++i) s[(size_t) i] = raw[i] != nullptr ? raw[i]->load() : tr::kSpecs[i].def;
    return s;
}

void TranceProcessor::applyValues (const float* v)
{
    for (int i = 0; i < tr::kNumParams; ++i)
    {
        if (i == tr::pQuality || i >= tr::pSmpMix) continue;       // quality + sampler/macro settings are user settings, never part of a preset
        if (auto* r = apvts.getParameter (tr::kSpecs[i].id))
            r->setValueNotifyingHost (r->convertTo0to1 (tr::clampParam (i, v[i])));
    }
}

void TranceProcessor::restore (const Snapshot& s) { applyValues (s.data()); }

void TranceProcessor::pushUndoSnapshot()
{
    const auto s = snapshot();
    if (! undoStack.empty() && undoStack.back() == s) return;
    undoStack.push_back (s);
    if (undoStack.size() > 128) undoStack.erase (undoStack.begin());
    redoStack.clear();
}

void TranceProcessor::beginEdit() { pushUndoSnapshot(); presetBroadcaster.sendChangeMessage(); }

void TranceProcessor::undo()
{
    if (undoStack.empty()) return;
    redoStack.push_back (snapshot());
    const auto s = undoStack.back(); undoStack.pop_back();
    restore (s);
    presetBroadcaster.sendChangeMessage();
}

void TranceProcessor::redo()
{
    if (redoStack.empty()) return;
    undoStack.push_back (snapshot());
    const auto s = redoStack.back(); redoStack.pop_back();
    restore (s);
    presetBroadcaster.sendChangeMessage();
}

void TranceProcessor::loadRef (tr::Ref r, bool recordUndo)
{
    r = tr::clampRef (r);
    if (recordUndo) pushUndoSnapshot();
    float v[tr::kNumParams];
    tr::presetValues (r, v);
    userName = {};
    curRef.store (packRef (r));
    applyValues (v);                       // one write per parameter
    tr::UserLibrary::pushHistory (currentId());
    presetBroadcaster.sendChangeMessage();
}

bool TranceProcessor::loadUser (const String& name, bool recordUndo)
{
    float v[tr::kNumParams];
    if (! tr::UserLibrary::loadByName (name, v)) return false;
    if (recordUndo) pushUndoSnapshot();
    userName = name;
    applyValues (v);
    tr::UserLibrary::pushHistory (currentId());
    presetBroadcaster.sendChangeMessage();
    return true;
}

void TranceProcessor::stepPreset (int dir)
{
    if (userName.isNotEmpty())                       // step through My Presets in order
    {
        const auto n = tr::UserLibrary::names();
        if (n.isEmpty()) { userName = {}; presetBroadcaster.sendChangeMessage(); return; }
        int i = n.indexOf (userName);
        i = i < 0 ? 0 : jlimit (0, n.size() - 1, i + dir);
        loadUser (n[i]);
        return;
    }
    auto r = currentRef();                           // stop at the first / last preset of the category
    const int first = r.idx / 100 * 100;              // arrows stay on the current page of 100
    r.idx = jlimit (first, jmin (first + 99, tr::count (r.bank, r.cat) - 1), r.idx + dir);
    loadRef (r);
}

void TranceProcessor::randomPreset()
{
    Random rnd;
    const int bank = rnd.nextInt (Range<int> (tr::bZensphere, tr::kNumBanks));
    const int cat = rnd.nextInt (tr::numCategories (bank));
    loadRef ({ bank, cat, rnd.nextInt (tr::count (bank, cat)) });
}

bool TranceProcessor::saveUser (const String& name)
{
    const auto s = snapshot();
    if (! tr::UserLibrary::save (name, s.data())) return false;
    userName = name.trim();
    presetBroadcaster.sendChangeMessage();
    return true;
}

// ---------------------------------------------------------------- state
// ---------------------------------------------------------------- one-shot sampler (blend)
bool TranceProcessor::loadSample (const File& f)
{
    AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<AudioFormatReader> r (fm.createReaderFor (f));
    if (r == nullptr || r->lengthInSamples < 16) return false;
    const int len = (int) jmin<int64> (r->lengthInSamples, (int64) (r->sampleRate * 30.0));
    AudioBuffer<float> b ((int) jmax<unsigned int> (2u, r->numChannels), len);
    b.clear();
    r->read (&b, 0, len, 0, true, true);
    if (r->numChannels == 1) b.copyFrom (1, 0, b, 0, 0, len);

    auto s = std::make_shared<tr::Sample>();
    s->sr = r->sampleRate; s->root = 60;
    s->L.assign (b.getReadPointer (0), b.getReadPointer (0) + len);
    s->R.assign (b.getReadPointer (1), b.getReadPointer (1) + len);

    sampleThumb.assign (400, 0.f);
    for (int i = 0; i < len; ++i)
    {
        const size_t bin = (size_t) ((int64) i * 400 / len);
        sampleThumb[bin] = jmax (sampleThumb[bin], std::abs (s->L[(size_t) i]));
    }
    const float mx = jmax (0.001f, *std::max_element (sampleThumb.begin(), sampleThumb.end()));
    for (auto& t : sampleThumb) t /= mx;

    std::shared_ptr<const tr::Sample> cs = s;
    retired.push_back (cs);
    if (retired.size() > 4) retired.erase (retired.begin());
    engine.setSample (cs);
    sampleName = f.getFileName(); samplePath = f.getFullPathName();
    if (raw[tr::pSmpMix] != nullptr && raw[tr::pSmpMix]->load() < 0.05f)       // first sample: start with an audible blend
        if (auto* p = apvts.getParameter ("smpMix")) p->setValueNotifyingHost (p->convertTo0to1 (0.6f));
    return true;
}

void TranceProcessor::clearSample()
{
    engine.setSample (nullptr);
    sampleThumb.clear(); sampleName = {}; samplePath = {};
}

void TranceProcessor::getStateInformation (MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("ref", String (tr::refId (currentRef())), nullptr);
    state.setProperty ("userName", userName, nullptr);
    state.setProperty ("oct", octave.load(), nullptr);
    state.setProperty ("samplePath", samplePath, nullptr);
    StringArray seq; for (auto& st : performer.steps) seq.add (String (st.load()));
    state.setProperty ("seq", seq.joinIntoString (","), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void TranceProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto s = ValueTree::fromXml (*xml);
            apvts.replaceState (s);
            tr::Ref r;
            if (tr::parseRef (s.getProperty ("ref", "0:0:0").toString().toStdString(), r)) curRef.store (packRef (r));
            else if (s.hasProperty ("program")) curRef.store (packRef ({ tr::bFactory, 0, jlimit (0, tr::bankTotal (tr::bFactory) - 1, (int) s.getProperty ("program")) }));
            userName = s.getProperty ("userName", "").toString();
            octave.store (jlimit (-3, 3, (int) s.getProperty ("oct", 0)));
            const String sp = s.getProperty ("samplePath", "").toString();
            if (sp.isNotEmpty() && File (sp).existsAsFile()) loadSample (File (sp)); else clearSample();
            const auto seq = StringArray::fromTokens (s.getProperty ("seq", "").toString(), ",", "");
            if (seq.size() == tr::Performer::kSteps)
                for (int i = 0; i < seq.size(); ++i) performer.steps[i].store (jlimit (-128, 127, seq[i].getIntValue()));
            undoStack.clear(); redoStack.clear();
            presetBroadcaster.sendChangeMessage();
        }
}

AudioProcessorEditor* TranceProcessor::createEditor() { return new TranceEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TranceProcessor(); }
