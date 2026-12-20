#include "PluginEditor.h"
#include <BinaryData.h>

using namespace juce;

namespace
{
constexpr float DW = 1672.f, DH = 941.f, BAR = 40.f;   // design size of the artwork + new options strip above it
const Colour cyan { 0xff3fd8e0 }, violet { 0xffa06bff };

// Positions measured on the supplied "Tranquility" design (1672 x 941).
struct K { const char* id; float cx, cy, r; };
const K kKnobs[] = {
    { "vol",     1514, 50,  26 }, { "vol",     1558, 696, 32 },
    { "atk",      118, 441, 30 }, { "dec",      242, 441, 30 }, { "sus",     366, 441, 30 }, { "rel",    489, 441, 30 },
    { "lfoRate",  668, 441, 30 }, { "lfoDepth", 790, 441, 30 },
    { "subOct",   364, 553, 24 }, { "fine",     628, 553, 24 },
    { "detune",  1233, 553, 24 }, { "spread",  1367, 553, 24 }, { "unison", 1488, 553, 24 },
    { "f1cut",    508, 697, 36 }, { "f1res",    636, 697, 36 }, { "f1drive", 497, 782, 22 }, { "f1env", 573, 782, 22 },
    { "f2cut",   1253, 697, 36 }, { "f2res",   1387, 697, 36 },
};
const K kToggles[] = { { "subOn", 45, 526, 15 }, { "f1On", 45, 635, 15 }, { "f2On", 746, 635, 15 } };
const int kZooms[] = { 40, 50, 60, 75, 100, 125, 150 };

// Custom animations: everything here is OFF until the user switches it on in Options > Custom Animations.
enum Tab { kTabMotion = 0 };
struct AnimSpec { const char* key; const char* label; int tab; };
const AnimSpec kAnims[kNumAnimations] = {
    { "animReadout", "Live Voices / CPU readout",   kTabMotion },
    { "animKeys",    "Keyboard glow from MIDI",     kTabMotion },
};
}

// ---------------------------------------------------------------- look and feel
void ArtLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider&)
{
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (1.5f);
    const auto c = b.getCentre();
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const float ang = start + pos * (end - start);
    const float th = jmax (2.f, r * 0.09f);
    Path track; track.addCentredArc (c.x, c.y, r, r, 0.f, start, end, true);
    g.setColour (Colour (0x40101a30)); g.strokePath (track, PathStrokeType (th));
    Path val; val.addCentredArc (c.x, c.y, r, r, 0.f, start, ang, true);
    g.setColour (cyan); g.strokePath (val, PathStrokeType (th, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (Colours::white);
    g.fillEllipse (Rectangle<float> (th * 2.f, th * 2.f).withCentre ({ c.x + r * std::sin (ang), c.y - r * std::cos (ang) }));
}

juce::Rectangle<float> ArtKeyboard::keyRect (int note) const
{
    const float ww = (float) getWidth() / (float) numWhite;
    int wi = 0;
    for (int n = firstNote; n < note; ++n) if (! isBlack (n)) ++wi;
    if (! isBlack (note)) return { (float) wi * ww, 0.f, ww, (float) getHeight() };
    return { (float) wi * ww - ww * 0.3f, 0.f, ww * 0.6f, (float) getHeight() * 0.62f };
}

int ArtKeyboard::noteAt (juce::Point<float> p) const
{
    for (int n = firstNote; n <= lastNote; ++n) if (isBlack (n) && keyRect (n).contains (p)) return n;
    for (int n = firstNote; n <= lastNote; ++n) if (! isBlack (n) && keyRect (n).contains (p)) return n;
    return -1;
}

void ArtKeyboard::press (const juce::MouseEvent& e)
{
    const int n = noteAt (e.position);
    if (n == down) return;
    release();
    if (n >= 0) { state.noteOn (1, n, 0.8f); down = n; }
    repaint();
}

void ArtKeyboard::release()
{
    if (down >= 0) { state.noteOff (1, down, 0.f); down = -1; }
}

void ArtKeyboard::paint (juce::Graphics& g)
{
    for (int n = firstNote; n <= lastNote; ++n)
        if (live ? state.isNoteOnForChannels (0xffff, n) : n == down)
        {
            g.setColour (isBlack (n) ? violet.withAlpha (0.7f) : cyan.withAlpha (0.45f));
            g.fillRect (keyRect (n));
        }
}

ArtKnob::ArtKnob()
{
    setSliderStyle (Slider::RotaryVerticalDrag);
    setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    setMouseDragSensitivity (160);
    setOpaque (false);
}

void ArtToggle::paintButton (Graphics& g, bool, bool)
{
    auto b = getLocalBounds().toFloat().reduced (1.f);
    if (getToggleState()) { g.setColour (cyan.withAlpha (0.9f)); g.drawEllipse (b, jmax (1.5f, b.getWidth() * 0.09f)); }
    else                  { g.setColour (Colour (0xcc070b16)); g.fillEllipse (b); }
}

// ---------------------------------------------------------------- editor
TranceEditor::TranceEditor (TranceProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      keyboard (p.keyboardState)
{
    setLookAndFeel (&lnf);
    setOpaque (true);
    skin = ImageCache::getFromMemory (BinaryData::skin_jpg, BinaryData::skin_jpgSize);

    for (const auto& k : kKnobs)
    {
        auto* kn = knobs.add (new ArtKnob());
        addAndMakeVisible (kn);
        kn->setPopupDisplayEnabled (true, true, this);
        knobAtt.add (new SliderParameterAttachment (*proc.apvts.getParameter (k.id), *kn, nullptr));
    }
    for (const auto& t : kToggles)
    {
        auto* tg = toggles.add (new ArtToggle());
        addAndMakeVisible (tg);
        toggleAtt.add (new ButtonParameterAttachment (*proc.apvts.getParameter (t.id), *tg, nullptr));
    }

    prevPreset.onClick = [this] { stepPreset (-1); };
    nextPreset.onClick = [this] { stepPreset (+1); };
    addAndMakeVisible (prevPreset); addAndMakeVisible (nextPreset);

    addAndMakeVisible (keyboard);

    zoomPct = jlimit (40, 150, (int) proc.apvts.state.getProperty ("zoom", 60));
    setResizable (false, false);
    setSize (roundToInt (DW * zoomPct / 100.f), roundToInt ((DH + BAR) * zoomPct / 100.f));

    loadAnimationFlags();
    proc.presetBroadcaster.addChangeListener (this);
    qualityAtt = std::make_unique<ParameterAttachment> (*proc.apvts.getParameter ("quality"), [this] (float) { onQualityChanged(); }, nullptr);
    qualityAtt->sendInitialUpdate();
    updateAnimations();          // nothing is running unless the user switched something on
}

TranceEditor::~TranceEditor()
{
    stopTimer();
    proc.presetBroadcaster.removeChangeListener (this);
    qualityAtt.reset();
    setLookAndFeel (nullptr);
}

Rectangle<int> TranceEditor::barArea() const { return { 0, 0, getWidth(), roundToInt (BAR * (float) getWidth() / DW) }; }

void TranceEditor::loadAnimationFlags()
{
    for (int i = 0; i < kNumAnimations; ++i)
        animOn[i] = (bool) proc.apvts.state.getProperty (kAnims[i].key, false);
}

bool TranceEditor::animationRunning (int i) const { return animOn[i] && kAnims[i].tab == activeTab && isShowing(); }

void TranceEditor::setAnimation (int i, bool on)
{
    animOn[i] = on;
    proc.apvts.state.setProperty (kAnims[i].key, on, nullptr);
    updateAnimations();
}

// The single place that decides what moves. When nothing is enabled there is no timer and no MIDI listener at all.
void TranceEditor::updateAnimations()
{
    if (animationRunning (0))
    {
        const int hz = jmin (10, tr::qualityFor ((int) proc.apvts.getRawParameterValue ("quality")->load()).uiFps);
        if (! isTimerRunning() || getTimerInterval() != 1000 / hz) startTimerHz (hz);
    }
    else
    {
        stopTimer();
        if (readout.isNotEmpty()) { readout = {}; repaint (barArea()); }
    }
    keyboard.setLive (animationRunning (1));
}

void TranceEditor::onQualityChanged()
{
    repaint (barArea());
    updateAnimations();
}

void TranceEditor::changeListenerCallback (ChangeBroadcaster*)
{
    loadAnimationFlags();
    repaint (scaled (120, 24, 265, 50));       // preset name only
    updateAnimations();
}

Rectangle<int> TranceEditor::scaled (float x, float y, float w, float h) const
{
    const float s = (float) getWidth() / DW;
    return { roundToInt (x * s), roundToInt ((y + BAR) * s), roundToInt (w * s), roundToInt (h * s) };
}

void TranceEditor::resized()
{
    const float s = (float) getWidth() / DW;
    if (skin.isValid() && (bg.getWidth() != getWidth() || bg.getHeight() != roundToInt (DH * s)))
        bg = skin.rescaled (getWidth(), roundToInt (DH * s), Graphics::highResamplingQuality);   // once per size, never per frame

    int i = 0;
    for (const auto& k : kKnobs) { const float r = k.r + 5.f; knobs[i++]->setBounds (scaled (k.cx - r, k.cy - r, r * 2.f, r * 2.f)); }
    i = 0;
    for (const auto& t : kToggles) { toggles[i++]->setBounds (scaled (t.cx - t.r, t.cy - t.r, t.r * 2.f, t.r * 2.f)); }
    prevPreset.setBounds (scaled (80, 34, 36, 32));
    nextPreset.setBounds (scaled (415, 34, 36, 32));
    keyboard.setBounds (scaled (230, 840, 1416, 88));

    const int bh = roundToInt (BAR * s);
    const int bw = roundToInt (150 * s), pad = roundToInt (8 * s), by = roundToInt (6 * s);
    optionsRect = { pad, by, bw, bh - by * 2 };
    qualityRect = { optionsRect.getRight() + pad, by, roundToInt (230 * s), bh - by * 2 };
    zoomRect    = { qualityRect.getRight() + pad, by, roundToInt (150 * s), bh - by * 2 };
}

void TranceEditor::paintBar (Graphics& g)
{
    const float s = (float) getWidth() / DW;
    const int bh = roundToInt (BAR * s);
    g.setGradientFill (ColourGradient (Colour (0xff0d1224), 0.f, 0.f, Colour (0xff060912), 0.f, (float) bh, false));
    g.fillRect (0, 0, getWidth(), bh);
    g.setColour (cyan.withAlpha (0.55f)); g.fillRect (0, bh - 1, getWidth(), 1);

    auto button = [&] (Rectangle<int> r, const String& text)
    {
        g.setColour (Colour (0xff111a33)); g.fillRoundedRectangle (r.toFloat(), 6.f * s);
        g.setColour (violet.withAlpha (0.8f)); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 6.f * s, 1.f);
        g.setColour (Colours::white); g.setFont (Font (jmax (11.f, 17.f * s), Font::bold));
        g.drawText (text, r, Justification::centred);
    };
    const int q = (int) proc.apvts.getRawParameterValue ("quality")->load();
    button (optionsRect, String (CharPointer_UTF8 ("\xE2\x9A\x99  Options  \xE2\x96\xBE")));
    button (qualityRect, "Quality: " + TranceProcessor::qualityNames()[q] + "  " + String (CharPointer_UTF8 ("\xE2\x96\xBE")));
    button (zoomRect,    "Size " + String (zoomPct) + "%  " + String (CharPointer_UTF8 ("\xE2\x96\xBE")));

    g.setColour (readout.isNotEmpty() ? Colour (0xff9fb8d0) : Colour (0xff4f6078)); g.setFont (Font (jmax (10.f, 15.f * s)));
    g.drawText (readout.isNotEmpty() ? readout : String ("Live readout off"), Rectangle<int> (zoomRect.getRight() + 10, 0, getWidth() - zoomRect.getRight() - 20, bh), Justification::centredRight);
}

void TranceEditor::paint (Graphics& g)
{
    const float s = (float) getWidth() / DW;
    g.fillAll (Colour (0xff060912));
    if (bg.isValid()) g.drawImageAt (bg, 0, roundToInt (BAR * s));
    paintBar (g);

    // preset name: cover the baked-in label and write the live preset name
    auto r = scaled (120, 24, 265, 50);
    g.setColour (Colour (0xff0a1226)); g.fillRect (r);
    g.setColour (Colours::white); g.setFont (Font (jmax (11.f, 24.f * s), Font::bold));
    g.drawText (proc.getProgramName (proc.getCurrentProgram()), r.removeFromTop (r.getHeight() * 6 / 10), Justification::bottomLeft);
    g.setColour (Colour (0xff6fb7d8)); g.setFont (Font (jmax (9.f, 14.f * s)));
    g.drawText ("Hazel Bandz", r, Justification::topLeft);

    // the baked Quality / Voices / Tune drop-downs are replaced by the real Options strip above
    auto q = scaled (1020, 14, 330, 66);
    g.setColour (Colour (0xff0a1226)); g.fillRect (q);
    g.setColour (Colour (0xff6fb7d8)); g.setFont (Font (jmax (9.f, 14.f * s)));
    g.drawText ("Quality, voices and size: use the Options bar above", q.reduced (4), Justification::centredLeft);
}

void TranceEditor::mouseDown (const MouseEvent& e)
{
    if (optionsRect.contains (e.getPosition())) showOptionsMenu();
    else if (qualityRect.contains (e.getPosition())) showQualityMenu();
    else if (zoomRect.contains (e.getPosition())) showZoomMenu();
}

void TranceEditor::setQuality (int idx)
{
    if (auto* p = proc.apvts.getParameter ("quality"))
    {
        p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 ((float) idx)); p->endChangeGesture();
    }
}

void TranceEditor::setZoom (int pct)
{
    zoomPct = jlimit (40, 150, pct);
    proc.apvts.state.setProperty ("zoom", zoomPct, nullptr);
    setSize (roundToInt (DW * zoomPct / 100.f), roundToInt ((DH + BAR) * zoomPct / 100.f));
}

void TranceEditor::stepPreset (int dir)
{
    const int n = proc.getNumPrograms();
    proc.setCurrentProgram ((proc.getCurrentProgram() + dir + n) % n);
}

void TranceEditor::showQualityMenu()
{
    PopupMenu m; const int cur = (int) proc.apvts.getRawParameterValue ("quality")->load();
    m.addSectionHeader ("Interface / engine quality");
    for (int i = 0; i < 4; ++i) m.addItem (100 + i, TranceProcessor::qualityNames()[i], true, cur == i);
    m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (qualityRect)),
                     [this] (int r) { if (r >= 100 && r < 104) setQuality (r - 100); });
}

void TranceEditor::showZoomMenu()
{
    PopupMenu m;
    for (int z : kZooms) m.addItem (200 + z, String (z) + "%", true, z == zoomPct);
    m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (zoomRect)),
                     [this] (int r) { if (r >= 240) setZoom (r - 200); });
}

void TranceEditor::showOptionsMenu()
{
    PopupMenu m;
    const int cur = (int) proc.apvts.getRawParameterValue ("quality")->load();
    PopupMenu q; for (int i = 0; i < 4; ++i) q.addItem (100 + i, TranceProcessor::qualityNames()[i], true, cur == i);
    m.addSubMenu ("Interface Quality", q);
    PopupMenu z; for (int v : kZooms) z.addItem (200 + v, String (v) + "%", true, v == zoomPct);
    m.addSubMenu ("Window Size", z);
    PopupMenu w; const int cw = (int) proc.apvts.getRawParameterValue ("wave")->load();
    const char* wn[] = { "Saw", "Square", "Triangle", "Sine" };
    for (int i = 0; i < 4; ++i) w.addItem (300 + i, wn[i], true, cw == i);
    m.addSubMenu ("Oscillator Wave", w);
    PopupMenu a;
    a.addSectionHeader ("Everything starts OFF");
    for (int i = 0; i < kNumAnimations; ++i) a.addItem (500 + i, kAnims[i].label, true, animOn[i]);
    a.addSeparator();
    a.addItem (510, "Turn all animations off");
    m.addSubMenu ("Custom Animations", a);
    m.addSeparator();
    m.addItem (400, "Panic (all notes off)");
    m.addItem (401, "Reset preset");
    m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (optionsRect)), [this] (int r)
    {
        if (r >= 100 && r < 104)      setQuality (r - 100);
        else if (r >= 240 && r < 360) setZoom (r - 200);
        else if (r >= 300 && r < 304) { if (auto* p = proc.apvts.getParameter ("wave")) p->setValueNotifyingHost (p->convertTo0to1 ((float) (r - 300))); }
        else if (r >= 500 && r < 500 + kNumAnimations) setAnimation (r - 500, ! animOn[r - 500]);
        else if (r == 510)            { for (int i = 0; i < kNumAnimations; ++i) setAnimation (i, false); }
        else if (r == 400)            proc.keyboardState.allNotesOff (0);
        else if (r == 401)            proc.setCurrentProgram (proc.getCurrentProgram());
    });
}

void TranceEditor::timerCallback()
{
    // Only ever running while "Live Voices / CPU readout" is on and the editor is visible.
    const String r = "Voices " + String (proc.activeVoices.load()) + "   CPU " + String (roundToInt (proc.cpuLoad.load() * 100.f)) + "%";
    if (r != readout)
    {
        readout = r;
        repaint (barArea());        // only the strip, never the whole window
    }
}
