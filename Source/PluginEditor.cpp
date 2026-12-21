#include "PluginEditor.h"
#include <BinaryData.h>

using namespace juce;

namespace
{
constexpr float DW = 1672.f, DH = 941.f;               // design size of the artwork; the top bar has a fixed pixel height
const Colour cyan { 0xff3fd8e0 }, violet { 0xffa06bff };

const int kZooms[] = { 50, 60, 75, 100, 125, 150 };
const char* const kSkinTabs[] = { "Silver", "Browser", "Custom Tone", "Studio", "Motion", "Traveler" };

// computer keyboard layout (semitones above the octave base note): A W S E D F T G Y H U J K O L P
struct KeyMap { char key; int semi; };
const KeyMap kKeyMap[] = { {'A',0},{'W',1},{'S',2},{'E',3},{'D',4},{'F',5},{'T',6},{'G',7},{'Y',8},{'H',9},{'U',10},{'J',11},{'K',12},{'O',13},{'L',14},{'P',15} };
constexpr int kNumKeyMap = 16;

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

void ArtLookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle, Slider&)
{
    const float cx = (float) x + (float) w * 0.5f, th = jmax (2.f, (float) w * 0.10f);
    g.setColour (cyan.withAlpha (0.55f));                                             // level line from the bottom of the track
    g.fillRoundedRectangle (cx - th * 0.5f, pos, th, (float) (y + h) - pos, th * 0.5f);
    auto cap = Rectangle<float> ((float) w * 0.9f, jmax (4.f, (float) w * 0.2f)).withCentre ({ cx, pos });
    g.setColour (cyan.withAlpha (0.3f));  g.fillRoundedRectangle (cap.expanded (2.f), 3.f);
    g.setColour (Colours::white.withAlpha (0.95f)); g.fillRoundedRectangle (cap, 2.f);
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
    if (n >= 0)
    {
        const float vel = juce::jlimit (0.35f, 1.f, 0.35f + 0.65f * e.position.y / juce::jmax (1.f, (float) getHeight()));   // lower on the key = harder
        downSounding = juce::jlimit (0, 127, n + shift());
        state.noteOn (1, downSounding, vel); down = n;
    }
    animate();
}

void ArtKeyboard::release()
{
    if (down >= 0) { state.noteOff (1, downSounding, 0.f); down = -1; downSounding = -1; animate(); }
}

bool ArtKeyboard::isHeld (int n) const
{
    const int snd = juce::jlimit (0, 127, n + shift());
    return n == down || (computerNotes != nullptr && (*computerNotes)[(size_t) snd])
        || (live && state.isNoteOnForChannels (0xffff, snd));
}

void ArtKeyboard::timerCallback()      // fast dip on press, softer spring back on release
{
    bool moving = false;
    for (int n = firstNote; n <= lastNote; ++n)
    {
        const float target = isHeld (n) ? 1.f : 0.f, d = depth[n];
        if (d == target) continue;
        depth[n] = target > d ? juce::jmin (1.f, d + 0.4f) : juce::jmax (0.f, d - 0.17f);
        moving = true;
    }
    if (moving) repaint(); else stopTimer();
}

void ArtKeyboard::paint (juce::Graphics& g)
{
    for (int n = firstNote; n <= lastNote; ++n)
    {
        const float d = depth[n];
        if (d <= 0.f || art == nullptr) continue;
        const auto r = keyRect (n).toNearestInt();
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (r);
        if (! isBlack (n))
            for (int m : { n - 1, n + 1 })
                if (m >= firstNote && m <= lastNote && isBlack (m)) g.excludeClipRegion (keyRect (m).toNearestInt());
        const int travel = juce::jmax (1, juce::roundToInt (d * (float) getHeight() * (isBlack (n) ? 0.025f : 0.045f)));
        g.drawImageAt (*art, -origin.x, -origin.y + travel);
        g.setColour (juce::Colours::black.withAlpha (0.7f * d));
        g.fillRect (r.withHeight (travel));
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.4f * d), 0.f, 0.f,
                             juce::Colours::transparentBlack, 0.f, (float) r.getHeight() * 0.7f, false));
        g.fillRect (r);
        g.setColour (accent.withAlpha (0.6f * d));
        g.fillRect (r.withTop (r.getBottom() - 2));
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

namespace
{
    struct ArtButton { int skin; float x, y; int action; };
    const ArtButton kArtButtons[] = {
        {0,776,607,3},{0,977,607,1},{0,1015,607,2},
        {1,1207,56,0},{1,1273,56,1},{1,1333,56,2},{1,91,57,4}, {1,1101,714,5},
        {2,1100,46,3},{2,1347,46,0},{2,1425,46,1},{2,1477,46,2},
        {3,1196,47,3},{3,1397,47,1},{3,1469,47,2},{3,1558,47,0},
        {4,1130,103,3},{4,395,50,4},
        {5,1196,56,3},{5,1406,56,0},{5,1467,56,1},{5,1512,56,2} };
    const float kWheels[6][5] = {   // pitch x, mod x, y, w, h (w = 0: none)
        {52,145,732,68,154}, {48,149,744,70,160}, {0,0,0,0,0}, {62,163,809,70,112}, {0,0,0,0,0}, {129,208,823,60,84} };
}

// ---------------------------------------------------------------- editor
TranceEditor::TranceEditor (TranceProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      keyboard (p.keyboardState), browser (p), skinBrowser (p)
{
    setLookAndFeel (&lnf);
    setOpaque (true);
    setWantsKeyboardFocus (true);
    addMouseListener (this, true);           // so a click on any child still gives the editor the keyboard
    skinIndex = jlimit (0, skins::kNumSkins - 1, (int) proc.apvts.state.getProperty ("skin", 4));

    prevPreset.onClick = [this] { stepPreset (-1); };
    nextPreset.onClick = [this] { stepPreset (+1); };
    addAndMakeVisible (prevPreset); addAndMakeVisible (nextPreset);

    keyboard.octaveShift = [this] { return proc.getOctave(); };
    keyboard.computerNotes = &computerNotes;
    addAndMakeVisible (keyboard);

    addChildComponent (skinBrowser);
    pitchWheel.setRange (-1.0, 1.0); modWheel.setRange (0.0, 1.0);
    pitchWheel.setValue (0.0); modWheel.setValue (proc.wheelMod.load());
    pitchWheel.onValueChange = [this] { proc.wheelBend.store ((float) pitchWheel.getValue()); };
    pitchWheel.onDragEnd = [this] { pitchWheel.setValue (0.0); };      // springs back like a real wheel
    modWheel.onValueChange = [this] { proc.wheelMod.store ((float) modWheel.getValue()); };
    for (auto* w : { &pitchWheel, &modWheel }) { w->setLookAndFeel (&lnf); addChildComponent (w); }
    skinBrowser.onClose = [this] { skinBrowser.setVisible (false); };
    skinBrowser.onLibrary = [this] { skinBrowser.setVisible (skinIndex == 1); browser.setVisible (true); browser.toFront (false); browser.showCurrent(); layoutBar(); repaint (barArea()); };
    addChildComponent (browser);
    browser.onClose = [this] { browser.setVisible (false); grabKeyboardFocus(); };

    zoomPct = jlimit (50, 150, (int) proc.apvts.state.getProperty ("zoom", 60));
    proc.setOctave ((int) proc.apvts.state.getProperty ("oct", proc.getOctave()));
    setResizable (false, false);
    setSize (roundToInt (DW * zoomPct / 100.f), roundToInt (DH * zoomPct / 100.f) + barHeight());
    buildSkin();

    loadAnimationFlags();
    refreshFavorite();
    proc.presetBroadcaster.addChangeListener (this);
    qualityAtt = std::make_unique<ParameterAttachment> (*proc.apvts.getParameter ("quality"), [this] (float) { onQualityChanged(); }, nullptr);
    qualityAtt->sendInitialUpdate();
    updateAnimations();          // nothing is running unless the user switched something on
}

TranceEditor::~TranceEditor()
{
    pitchWheel.setLookAndFeel (nullptr); modWheel.setLookAndFeel (nullptr); proc.wheelBend.store (0.f);
    stopTimer();
    for (int k = 0; k < kNumKeyMap; ++k) if (keyNote[k] > 0) proc.keyboardState.noteOff (1, keyNote[k], 0.f);
    proc.presetBroadcaster.removeChangeListener (this);
    qualityAtt.reset();
    setLookAndFeel (nullptr);
}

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
    layoutBar();
    repaint (barArea());
    updateAnimations();
}

void TranceEditor::changeListenerCallback (ChangeBroadcaster*)
{
    loadAnimationFlags();
    refreshFavorite();
    layoutBar();
    repaint (barArea());
    if (skins::kSkins[skinIndex].nameBox.w > 0) repaint (scaledBox (skins::kSkins[skinIndex].nameBox));       // preset name only
    updateAnimations();
}

Rectangle<int> TranceEditor::scaled (float x, float y, float w, float h) const
{
    const float s = (float) getWidth() / DW;
    return { roundToInt (x * s), roundToInt (y * s) + barHeight(), roundToInt (w * s), roundToInt (h * s) };
}

void TranceEditor::buildSkin()
{
    static const char* const data[] = { BinaryData::skin_1_jpg, BinaryData::skin_2_jpg, BinaryData::skin_3_jpg,
                                        BinaryData::skin_4_jpg, BinaryData::skin_5_jpg, BinaryData::skin_6_jpg };
    static const int sizes[] = { BinaryData::skin_1_jpgSize, BinaryData::skin_2_jpgSize, BinaryData::skin_3_jpgSize,
                                 BinaryData::skin_4_jpgSize, BinaryData::skin_5_jpgSize, BinaryData::skin_6_jpgSize };
    const auto& sk = skins::kSkins[skinIndex];

    knobAtt.clear(); faderAtt.clear(); toggleAtt.clear();      // attachments first, then the components they point at
    knobs.clear(); faders.clear(); toggles.clear();

    for (int i = 0; i < sk.nKnobs; ++i)
    {
        auto* kn = knobs.add (new ArtKnob());
        addAndMakeVisible (kn);
        kn->setPopupDisplayEnabled (true, true, this);
        kn->onDragStart = [this] { proc.beginEdit(); };          // one undo step per drag
        knobAtt.add (new SliderParameterAttachment (*proc.apvts.getParameter (sk.knobs[i].id), *kn, nullptr));
    }
    for (int i = 0; i < sk.nFaders; ++i)
    {
        auto* f = faders.add (new ArtFader());
        addAndMakeVisible (f);
        f->setPopupDisplayEnabled (true, true, this);
        f->onDragStart = [this] { proc.beginEdit(); };
        faderAtt.add (new SliderParameterAttachment (*proc.apvts.getParameter (sk.faders[i].id), *f, nullptr));
    }
    for (int i = 0; i < sk.nToggles; ++i)
    {
        auto* tg = toggles.add (new ArtToggle());
        addAndMakeVisible (tg);
        tg->onStateChange = [this, tg] { if (tg->isDown()) proc.beginEdit(); };   // press happens before the toggle flips
        toggleAtt.add (new ButtonParameterAttachment (*proc.apvts.getParameter (sk.toggles[i].id), *tg, nullptr));
    }

    skin = ImageCache::getFromMemory (data[skinIndex], sizes[skinIndex]);
    bg = {};
    keyboard.setWhiteKeys (sk.whiteKeys);
    static const juce::uint32 accents[] { 0xffdfe8ff, 0xff4fe3ff, 0xffff5fd2, 0xffa878ff, 0xff52ffc8, 0xffffb45a };
    keyboard.accent = juce::Colour (accents[skinIndex]);
    keyboard.art = &bg;
    skinBrowser.setVisible (skinIndex == 1);
    skinBrowser.overlay = skinIndex != 1;
    for (auto* w : { &pitchWheel, &modWheel }) w->setVisible (kWheels[skinIndex][3] > 0);
    artButtons.clear();
    for (const auto& b : kArtButtons)
    {
        if (b.skin != skinIndex) continue;
        auto* h = artButtons.add (new HitArea());
        const int a = b.action;
        h->onClick = [this, a] { if (a == 0) proc.randomPreset(); else if (a == 1) proc.undo(); else if (a == 2) proc.redo();
                                 else if (a == 3) toggleBrowser(); else if (a == 4) toggleFavorite();
                                 else
                                 {
                                     PopupMenu m;
                                     auto* p = proc.apvts.getParameter ("poly");
                                     for (int v : { 1, 4, 8, 16, 32 })
                                         m.addItem (String (v), true, roundToInt (p->convertFrom0to1 (p->getValue())) == v,
                                                    [this, p, v] { p->setValueNotifyingHost (p->convertTo0to1 ((float) v)); repaint(); });
                                     m.showMenuAsync (PopupMenu::Options());
                                 } };
        addAndMakeVisible (h);
    }

    // colour used to cover the baked preset name: the Motion art keeps its measured colour, the others sample their own panel
    nameFill = Colour (0xff0a1226);
    if (skinIndex != 4 && sk.nameBox.w > 0 && skin.isValid())
    {
        float r = 0.f, gr = 0.f, b = 0.f; int n = 0;
        for (int x = (int) sk.nameBox.x; x < (int) (sk.nameBox.x + sk.nameBox.w); x += 4)
            for (int y : { (int) sk.nameBox.y + 1, (int) (sk.nameBox.y + sk.nameBox.h) - 2 })
            {
                const auto c = skin.getPixelAt (x, y);
                r += c.getFloatRed(); gr += c.getFloatGreen(); b += c.getFloatBlue(); ++n;
            }
        if (n > 0) nameFill = Colour::fromFloatRGBA (r / (float) n, gr / (float) n, b / (float) n, 1.f);
    }
    browser.toFront (false);                 // the library overlay always sits above the freshly added controls
    resized();
    repaint();
}

void TranceEditor::setSkin (int idx)
{
    idx = jlimit (0, skins::kNumSkins - 1, idx);
    if (idx == skinIndex) return;
    skinIndex = idx;
    proc.apvts.state.setProperty ("skin", skinIndex, nullptr);
    buildSkin();
    updateAnimations();
}

void TranceEditor::resized()
{
    if (getWidth() <= 0) return;
    const auto& sk = skins::kSkins[skinIndex];
    const float s = (float) getWidth() / DW;
    if (skin.isValid() && (bg.getWidth() != getWidth() || bg.getHeight() != roundToInt (DH * s)))
        bg = skin.rescaled (getWidth(), roundToInt (DH * s), Graphics::highResamplingQuality);   // once per size, never per frame

    for (int i = 0; i < knobs.size(); ++i)   { const auto& k = sk.knobs[i]; const float r = k.r + 5.f; knobs[i]->setBounds (scaled (k.cx - r, k.cy - r, r * 2.f, r * 2.f)); }
    for (int i = 0; i < faders.size(); ++i)  { const auto& f = sk.faders[i]; faders[i]->setBounds (scaled (f.cx - f.halfW, f.top, f.halfW * 2.f, f.bottom - f.top)); }
    for (int i = 0; i < toggles.size(); ++i) { const auto& t = sk.toggles[i]; toggles[i]->setBounds (scaled (t.cx - t.r, t.cy - t.r, t.r * 2.f, t.r * 2.f)); }

    auto arrow = [&] (HitArea& h, const skins::Box& b)
    {
        h.setVisible (b.w > 0.f);
        if (b.w > 0.f) h.setBounds (scaled (b.x - b.w * 0.5f, b.y - b.h * 0.5f, b.w, b.h));
    };
    arrow (prevPreset, sk.prev);
    arrow (nextPreset, sk.next);
    keyboard.setBounds (scaledBox (sk.keys));
    keyboard.origin = keyboard.getPosition() - juce::Point<int> (0, barHeight());
    const auto& wh = kWheels[skinIndex];
    pitchWheel.setBounds (scaled (wh[0], wh[2], wh[3], wh[4]));
    modWheel.setBounds (scaled (wh[1], wh[2], wh[3], wh[4]));
    for (int i = 0, j = 0; i < juce::numElementsInArray (kArtButtons); ++i)
        if (kArtButtons[i].skin == skinIndex && j < artButtons.size())
            artButtons[j++]->setBounds (scaled (kArtButtons[i].x - 24.f, kArtButtons[i].y - 22.f, 48.f, 44.f));
    skinBrowser.setTransform (juce::AffineTransform::scale (s).translated (0.f, (float) barHeight()));
    skinBrowser.setBounds (424, 102, SkinBrowser::kW, SkinBrowser::kH);
    browser.setBounds (skinArea().reduced (jmax (10, getWidth() / 60)));
    layoutBar();
}

// ---------------------------------------------------------------- top bar
void TranceEditor::layoutBar()
{
    items.clear();
    const int W = getWidth();
    if (W <= 0) return;
    const int rowH = 26, y1 = 5, y2 = 33, gap = 4;
    auto add = [this] (Rectangle<int> r, Kind k, const String& t, std::function<void()> fn, bool on = false, bool enabled = true)
    {
        Item it; it.r = r; it.kind = k; it.text = t; it.fn = std::move (fn); it.on = on; it.enabled = enabled; items.push_back (std::move (it));
    };

    // row 1: one visible tab per interface, plus quality / size
    const int q = (int) proc.apvts.getRawParameterValue ("quality")->load();
    const int sizeW = 76, qualW = 150;
    const int tabW = jlimit (80, 140, (W - sizeW - qualW - gap * 4 - 12) / skins::kNumSkins);
    int x = 6;
    for (int i = 0; i < skins::kNumSkins; ++i, x += tabW)
        add ({ x, y1, tabW - gap, rowH }, kTab, String (i + 1) + "  " + kSkinTabs[i], [this, i] { setSkin (i); }, i == skinIndex);
    const Rectangle<int> sizeR (W - 6 - sizeW, y1, sizeW, rowH), qualR (sizeR.getX() - gap - qualW, y1, qualW, rowH);
    add (qualR, kBtn, "Quality: " + TranceProcessor::qualityNames()[q].upToFirstOccurrenceOf (" ", false, false), [this] { showQualityMenu(); });
    add (sizeR, kBtn, "Size " + String (zoomPct) + "%", [this] { showZoomMenu(); });

    // row 2: preset header
    x = 6;
    add ({ x, y2, 30, rowH }, kPrev, {}, [this] { stepPreset (-1); }); x += 30 + gap;
    const int nameW = jlimit (130, 300, W / 6);
    add ({ x, y2, nameW, rowH }, kName, proc.currentName(), [this] { toggleBrowser(); }); x += nameW + gap;
    add ({ x, y2, 30, rowH }, kNext, {}, [this] { stepPreset (+1); }); x += 30 + gap;
    add ({ x, y2, 30, rowH }, kStar, {}, [this] { toggleFavorite(); }, favOn); x += 30 + gap;
    add ({ x, y2, 40, rowH }, kBtn, "Rnd", [this] { proc.randomPreset(); }); x += 40 + gap;
    add ({ x, y2, 48, rowH }, kBtn, "Undo", [this] { proc.undo(); }, false, proc.canUndo()); x += 48 + gap;
    add ({ x, y2, 48, rowH }, kBtn, "Redo", [this] { proc.redo(); }, false, proc.canRedo()); x += 48 + gap;
    add ({ x, y2, 78, rowH }, kBtn, "Library", [this] { toggleBrowser(); }, browser.isVisible()); x += 78 + gap * 3;

    // row 2: performance
    add ({ x, y2, 30, rowH }, kBtn, "Oct-", [this] { changeOctave (-1); }); x += 30 + gap;
    add ({ x, y2, 54, rowH }, kLabel, "Oct " + String (proc.getOctave() > 0 ? "+" : "") + String (proc.getOctave()), nullptr); x += 54 + gap;
    add ({ x, y2, 30, rowH }, kBtn, "Oct+", [this] { changeOctave (+1); }); x += 30 + gap;
    add ({ x, y2, 46, rowH }, kBtn, "Hold", [this] { proc.setHold (! proc.isHold()); layoutBar(); repaint (barArea()); }, proc.isHold()); x += 46 + gap;
    add ({ x, y2, 52, rowH }, kBtn, "Panic", [this] { proc.panic(); computerNotes.reset(); layoutBar(); repaint(); }); x += 52 + gap * 3;
    add ({ x, y2, 86, rowH }, kBtn, "Options", [this] { showOptionsMenu(); }); x += 86 + gap * 2;
    readoutRect = { x, y2, jmax (0, W - x - 8), rowH };
}

void TranceEditor::paintBar (Graphics& g)
{
    const int bh = barHeight();
    g.setGradientFill (ColourGradient (Colour (0xff0d1224), 0.f, 0.f, Colour (0xff060912), 0.f, (float) bh, false));
    g.fillRect (0, 0, getWidth(), bh);
    g.setColour (cyan.withAlpha (0.55f)); g.fillRect (0, bh - 1, getWidth(), 1);

    for (const auto& it : items)
    {
        auto r = it.r.toFloat();
        const float a = it.enabled ? 1.f : 0.35f;
        const auto c = it.r.getCentre().toFloat();
        switch (it.kind)
        {
            case kTab:
                g.setColour (it.on ? Colour (0xff23407a) : Colour (0xff111a33)); g.fillRoundedRectangle (r, 6.f);
                g.setColour (it.on ? cyan : violet.withAlpha (0.5f)); g.drawRoundedRectangle (r.reduced (0.5f), 6.f, it.on ? 2.f : 1.f);
                g.setColour (it.on ? Colours::white : Colour (0xffb9c6e0)); g.setFont (Font (14.f, it.on ? Font::bold : Font::plain));
                g.drawText (it.text, it.r, Justification::centred, true);
                break;
            case kBtn:
                g.setColour (it.on ? Colour (0xff1f6b78) : Colour (0xff111a33)); g.fillRoundedRectangle (r, 6.f);
                g.setColour ((it.on ? cyan : violet.withAlpha (0.8f)).withMultipliedAlpha (a)); g.drawRoundedRectangle (r.reduced (0.5f), 6.f, 1.f);
                g.setColour (Colours::white.withAlpha (a)); g.setFont (Font (13.f, Font::bold));
                g.drawText (it.text, it.r, Justification::centred, true);
                break;
            case kPrev: case kNext:
            {
                g.setColour (Colour (0xff111a33)); g.fillRoundedRectangle (r, 6.f);
                g.setColour (violet.withAlpha (0.8f)); g.drawRoundedRectangle (r.reduced (0.5f), 6.f, 1.f);
                const float d = it.kind == kPrev ? -1.f : 1.f;
                Path p; p.startNewSubPath (c.x - 4.f * d, c.y - 7.f); p.lineTo (c.x + 4.f * d, c.y); p.lineTo (c.x - 4.f * d, c.y + 7.f);
                g.setColour (Colours::white); g.strokePath (p, PathStrokeType (2.6f, PathStrokeType::curved, PathStrokeType::rounded));
                break;
            }
            case kStar:
            {
                g.setColour (Colour (0xff111a33)); g.fillRoundedRectangle (r, 6.f);
                g.setColour (it.on ? Colour (0xffffc94a) : violet.withAlpha (0.8f)); g.drawRoundedRectangle (r.reduced (0.5f), 6.f, 1.f);
                Path p; p.addStar (c, 5, 5.f, 11.f);
                if (it.on) { g.setColour (Colour (0xffffc94a)); g.fillPath (p); }
                else       { g.setColour (Colour (0xffb9c6e0)); g.strokePath (p, PathStrokeType (1.4f)); }
                break;
            }
            case kName:
                g.setColour (Colour (0xff0a1226)); g.fillRoundedRectangle (r, 6.f);
                g.setColour (cyan.withAlpha (0.7f)); g.drawRoundedRectangle (r.reduced (0.5f), 6.f, 1.f);
                g.setColour (Colours::white); g.setFont (Font (15.f, Font::bold));
                g.drawText (it.text, it.r.reduced (8, 0), Justification::centredLeft, true);
                break;
            case kLabel:
                g.setColour (Colour (0xff9fb8d0)); g.setFont (Font (13.f, Font::bold));
                g.drawText (it.text, it.r, Justification::centred, true);
                break;
        }
    }

    g.setColour (readout.isNotEmpty() ? Colour (0xff9fb8d0) : Colour (0xff4f6078)); g.setFont (Font (13.f));
    g.drawText (readout.isNotEmpty() ? readout : proc.currentCategory(), readoutRect, Justification::centredRight, true);
}

void TranceEditor::toggleBrowser()
{
    if (! browser.isVisible() && skinIndex != 1)   // same browser on every skin
    {
        skinBrowser.setVisible (! skinBrowser.isVisible()); skinBrowser.toFront (false); return;
    }
    const bool show = ! browser.isVisible();
    browser.setVisible (show);
    if (show) { browser.toFront (false); browser.showCurrent(); }
    else grabKeyboardFocus();
    layoutBar(); repaint (barArea());
}

void TranceEditor::toggleFavorite()
{
    tr::UserLibrary::setFavorite (proc.currentId(), ! favOn);
    refreshFavorite(); layoutBar(); repaint (barArea());
}

void TranceEditor::paint (Graphics& g)
{
    const float s = (float) getWidth() / DW;
    g.fillAll (Colour (0xff060912));
    if (bg.isValid()) g.drawImageAt (bg, 0, barHeight());
    paintBar (g);

    const auto& sk = skins::kSkins[skinIndex];
    const auto name = proc.currentName();

    // preset name: cover the baked-in label and write the live preset name
    if (sk.nameBox.w > 0.f)
    {
        auto r = scaledBox (sk.nameBox);
        g.setColour (nameFill); g.fillRect (r);
        g.setColour (Colours::white);
        if (sk.nameStyle == 1)
        {
            g.setFont (Font (jmax (11.f, 24.f * s), Font::bold));
            g.drawText (name, r.removeFromTop (r.getHeight() * 6 / 10), Justification::bottomLeft);
            g.setColour (Colour (0xff6fb7d8)); g.setFont (Font (jmax (9.f, 14.f * s)));
            g.drawText (proc.currentCategory(), r, Justification::topLeft);
        }
        else
        {
            g.setFont (Font (jmax (11.f, 24.f * s), Font::bold));
            g.drawText (name, r, Justification::centred);
        }
    }

    // the baked Quality / Voices / Tune drop-downs (Motion art) are replaced by the real top bar
    if (sk.extraCover.w > 0.f)
    {
        auto q = scaledBox (sk.extraCover);
        g.setColour (Colour (0xff0a1226)); g.fillRect (q);
        g.setColour (Colour (0xff6fb7d8)); g.setFont (Font (jmax (9.f, 14.f * s)));
        g.drawText ("Quality, voices and size: use the bar above", q.reduced (4), Justification::centredLeft);
    }

    if (skinIndex == 1)       // live value over the painted Polyphony box
    {
        const auto r = scaled (1064.f, 699.f, 54.f, 30.f);
        g.setColour (Colour (0xff0a1226)); g.fillRect (r);
        g.setColour (Colours::white); g.setFont ((float) r.getHeight() * 0.7f);
        g.drawText (String (roundToInt (proc.apvts.getRawParameterValue ("poly")->load())), r, Justification::centred, false);
    }
}

void TranceEditor::mouseDown (const MouseEvent& e)
{
    if (dynamic_cast<TextEditor*> (e.eventComponent) != nullptr || e.eventComponent->findParentComponentOfClass<TextEditor>() != nullptr) return;
    grabKeyboardFocus();
    if (e.eventComponent != this) return;
    if (e.y < barHeight())
    {
        for (const auto& it : items)
            if (it.r.contains (e.getPosition()) && it.enabled && it.fn) { auto fn = it.fn; fn(); return; }   // copy: fn may rebuild the item list
        return;
    }
    const auto& sk = skins::kSkins[skinIndex];
    if (e.eventComponent == this && sk.nameBox.w > 0.f && scaledBox (sk.nameBox).contains (e.getPosition())) toggleBrowser();   // click the baked name to open the library
}

void TranceEditor::mouseMove (const MouseEvent& e)
{
    if (e.eventComponent != this) return;
    bool hand = false;
    if (e.y < barHeight()) for (const auto& it : items) if (it.fn && it.enabled && it.r.contains (e.getPosition())) { hand = true; break; }
    const auto& sk = skins::kSkins[skinIndex];
    if (e.y >= barHeight() && sk.nameBox.w > 0.f && scaledBox (sk.nameBox).contains (e.getPosition())) hand = true;
    setMouseCursor (hand ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
}

// scroll the mouse wheel over a preset name (top bar or the artwork's name box) to flip through presets
void TranceEditor::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
{
    if (e.eventComponent != this) return;
    const auto& sk = skins::kSkins[skinIndex];
    bool over = sk.nameBox.w > 0.f && scaledBox (sk.nameBox).contains (e.getPosition());
    if (e.y < barHeight()) for (const auto& it : items) if (it.kind == kName && it.r.contains (e.getPosition())) over = true;
    if (! over || browser.isVisible()) return;
    wheelAcc += w.deltaY * (w.isReversed ? -1.f : 1.f);
    while (wheelAcc >= 0.2f)  { stepPreset (-1); wheelAcc -= 0.2f; }
    while (wheelAcc <= -0.2f) { stepPreset (+1); wheelAcc += 0.2f; }
}

// ---------------------------------------------------------------- computer keyboard
bool TranceEditor::keyPressed (const KeyPress& k)
{
    const auto mods = k.getModifiers();
    const auto ch = (int) CharacterFunctions::toUpperCase ((juce_wchar) k.getTextCharacter());
    if (mods.isCommandDown())
    {
        if (ch == 'Z') { if (mods.isShiftDown()) proc.redo(); else proc.undo(); return true; }
        if (ch == 'Y') { proc.redo(); return true; }
        return false;
    }
    if (mods.isAltDown() && ch >= '1' && ch < '1' + skins::kNumSkins) { setSkin (ch - '1'); layoutBar(); repaint(); return true; }
    if (k == KeyPress::escapeKey && skinIndex != 1 && skinBrowser.isVisible()) { skinBrowser.setVisible (false); return true; }
    if (k == KeyPress::escapeKey) { if (browser.isVisible()) toggleBrowser(); else { proc.panic(); computerNotes.reset(); keyboard.animate(); repaint(); } return true; }
    if (k == KeyPress::leftKey)  { stepPreset (-1); return true; }
    if (k == KeyPress::rightKey) { stepPreset (+1); return true; }
    if (ch == 'Z' || ch == 'X') return true;                                  // consumed; handled on the key edge in keyStateChanged
    for (const auto& m : kKeyMap) if (ch == m.key) return true;
    return false;
}

bool TranceEditor::keyStateChanged (bool)
{
    if (ModifierKeys::currentModifiers.isCommandDown() || ModifierKeys::currentModifiers.isAltDown() || browser.isVisible()
        || dynamic_cast<TextEditor*> (Component::getCurrentlyFocusedComponent()) != nullptr)
    {
        // release anything that is still sounding, but never start new notes while a shortcut / the library is in use
        for (int k = 0; k < kNumKeyMap; ++k)
            if (keyNote[k] > 0 && ! KeyPress::isKeyCurrentlyDown (kKeyMap[k].key)) { proc.keyboardState.noteOff (1, keyNote[k], 0.f); computerNotes[(size_t) keyNote[k]] = false; keyNote[k] = 0; }
        keyboard.animate();
        return false;
    }

    bool used = false;
    const bool z = KeyPress::isKeyCurrentlyDown ('Z'), x = KeyPress::isKeyCurrentlyDown ('X');
    if (z && ! zWasDown) { changeOctave (-1); used = true; }
    if (x && ! xWasDown) { changeOctave (+1); used = true; }
    zWasDown = z; xWasDown = x;

    const int base = 60 + 12 * proc.getOctave();
    for (int k = 0; k < kNumKeyMap; ++k)
    {
        const bool down = KeyPress::isKeyCurrentlyDown (kKeyMap[k].key);
        if (down && keyNote[k] == 0)
        {
            const int note = jlimit (0, 127, base + kKeyMap[k].semi);
            keyNote[k] = note; computerNotes[(size_t) note] = true;
            proc.keyboardState.noteOn (1, note, 0.8f); used = true;
        }
        else if (! down && keyNote[k] > 0)
        {
            proc.keyboardState.noteOff (1, keyNote[k], 0.f);
            computerNotes[(size_t) keyNote[k]] = false; keyNote[k] = 0; used = true;
        }
    }
    if (used) keyboard.animate();
    return used;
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
    zoomPct = jlimit (50, 150, pct);
    proc.apvts.state.setProperty ("zoom", zoomPct, nullptr);
    setSize (roundToInt (DW * zoomPct / 100.f), roundToInt (DH * zoomPct / 100.f) + barHeight());
}

void TranceEditor::showQualityMenu()
{
    PopupMenu m; const int cur = (int) proc.apvts.getRawParameterValue ("quality")->load();
    m.addSectionHeader ("Interface / engine quality");
    for (int i = 0; i < 4; ++i) m.addItem (100 + i, TranceProcessor::qualityNames()[i], true, cur == i);
    Rectangle<int> target; for (const auto& it : items) if (it.kind == kBtn && it.text.startsWith ("Quality")) target = it.r;
    m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (target)),
                     [this] (int r) { if (r >= 100 && r < 104) setQuality (r - 100); });
}

void TranceEditor::showZoomMenu()
{
    PopupMenu m;
    for (int z : kZooms) m.addItem (200 + z, String (z) + "%", true, z == zoomPct);
    Rectangle<int> target; for (const auto& it : items) if (it.kind == kBtn && it.text.startsWith ("Size")) target = it.r;
    m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (target)),
                     [this] (int r) { if (r >= 250) setZoom (r - 200); });
}

void TranceEditor::showHelp()
{
    AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "Keyboard and mouse",
        "Computer keyboard plays notes:  A W S E D F T G Y H U J K O L P\n"
        "Z / X = octave down / up   (Oct- / Oct+ in the bar)\n"
        "Left / Right arrow = previous / next preset\n"
        "Mouse wheel over the preset name = flip presets\n"
        "Click the preset name or Library = open the preset library\n"
        "Ctrl+Z / Ctrl+Shift+Z (or Ctrl+Y) = undo / redo\n"
        "Esc = panic (all notes off), or close the library\n"
        "Alt+1 ... Alt+6 = switch interface\n"
        "On-screen keys: drag across them to glide; click lower on a key for a harder note.\n\n"
        "Some DAWs keep the computer keyboard for themselves; in that case use the on-screen keys or a MIDI keyboard.", "OK", this);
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
    m.addItem (402, "Keyboard and mouse help...");
    Rectangle<int> target; for (const auto& it : items) if (it.kind == kBtn && it.text == "Options") target = it.r;
    m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (target)), [this] (int r)
    {
        if (r >= 100 && r < 104)      setQuality (r - 100);
        else if (r >= 250 && r < 360) setZoom (r - 200);
        else if (r >= 300 && r < 304) { proc.beginEdit(); if (auto* p = proc.apvts.getParameter ("wave")) p->setValueNotifyingHost (p->convertTo0to1 ((float) (r - 300))); }
        else if (r >= 500 && r < 500 + kNumAnimations) setAnimation (r - 500, ! animOn[r - 500]);
        else if (r == 510)            { for (int i = 0; i < kNumAnimations; ++i) setAnimation (i, false); }
        else if (r == 400)            { proc.panic(); computerNotes.reset(); repaint(); }
        else if (r == 401)            { if (proc.currentIsUser()) proc.loadUser (proc.currentName()); else proc.loadRef (proc.currentRef()); }
        else if (r == 402)            showHelp();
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
