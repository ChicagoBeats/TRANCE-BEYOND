// The Browser skin's centre panel: live BROWSER / ARPEGGIO / MODULATION / EFFECTS / SEQUENCER / PRESETS tabs.
// Laid out in artwork pixels (origin 424,102); the editor scales it with a transform.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "UserLibrary.h"

class SkinBrowser : public juce::Component, private juce::ChangeListener, private juce::Timer
{
public:
    static constexpr int kW = 834, kH = 544;
    std::function<void()> onLibrary, onClose;
    bool overlay = false;     // opened over one of the other skins

    explicit SkinBrowser (TranceProcessor& p) : proc (p)
    {
        setLookAndFeel (&look);                 // normal controls here, not the see-through artwork style
        search.setTextToShowWhenEmpty ("Search or number", juce::Colours::grey);
        search.onTextChange = [this] { top = 0; rebuild(); repaint(); };
        search.onEscapeKey = [this] { search.setText ({}); };
        addAndMakeVisible (search);
        search.setBounds (600, 81, 228, 32);
        proc.presetBroadcaster.addChangeListener (this);
        follow();
        setTab (0);
    }
    ~SkinBrowser() override { proc.presetBroadcaster.removeChangeListener (this); setLookAndFeel (nullptr); }

    bool hitTest (int, int y) override { return y < 38 || y >= 76; }      // the gap under the tabs is artwork
    void visibilityChanged() override { if (isVisible()) { startTimerHz (8); rebuild(); } else stopTimer(); }

    void paint (juce::Graphics& g) override
    {
        for (int i = 0; i < 6; ++i) box (g, tabRect (i), tabName (i), i == tab, juce::Justification::centred);
        g.setColour (juce::Colour (0xff0a0b2e)); g.fillRoundedRectangle (0.f, 76.f, (float) kW, (float) kH - 76.f, 10.f);
        if (tab == 0) paintBrowser (g);
        else
        {
            text (g, { 0, 84, kW, 34 }, tabName (tab), 24.f, juce::Justification::centred);
            for (auto* s : sliders) text (g, { s->getX(), s->getY() - 22, s->getWidth(), 20 }, s->getName(), 15.f, juce::Justification::centred);
            if (tab == 4) paintSteps (g);
        }
        box (g, { 4, 502, kW - 8, 38 }, proc.currentName(), false, juce::Justification::centredLeft);
        text (g, { 400, 502, 420, 38 }, "CPU: " + juce::String (juce::roundToInt (proc.cpuLoad.load() * 100.f)) + "%    Voices: "
                  + juce::String (proc.activeVoices.load()), 17.f, juce::Justification::centredRight);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        dragged = 0; downStep = tab == 4 ? stepAt (e.getPosition()) : -1;
        if (downStep >= 0) downValue = proc.performer.steps[downStep].load();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (downStep >= 0) { setStepNote (downStep, downValue, -e.getDistanceFromDragStartY() / 8); return; }
        if (tab != 0) return;
        const int rows = -e.getDistanceFromDragStartY() / kRowH;
        if (rows != dragged) { scroll (e.getMouseDownX() >= 305, rows - dragged); dragged = rows; }
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (e.mouseWasDraggedSinceMouseDown()) return;
        const auto p = e.getPosition();
        for (int i = 0; i < 6; ++i) if (tabRect (i).contains (p)) { setTab (i); return; }
        if (downStep >= 0) { const int v = proc.performer.steps[downStep].load(); proc.performer.steps[downStep].store (-v - 1); repaint(); return; }
        if (tab != 0) return;
        if (p.y < 118) { if (p.x < 300 && overlay && onClose) onClose(); else if (p.x >= 310 && p.x < 590 && onLibrary) onLibrary(); return; }
        const int i = (p.y - 124) / kRowH;
        if (p.y < 124 || i >= kRows) return;
        if (p.x < 305)
        {
            const int c = catTop + i;
            if (c < (int) cats().size() && cats()[(size_t) c].kind != 1)
            {
                const auto r = cats()[(size_t) c];
                userSel = r.kind == 2;
                if (! userSel) { bank = r.bank; cat = r.cat; }
                top = page = 0; search.setText ({}, false); rebuild();
            }
        }
        else if (top + i < (int) list.size())
        {
            const auto item = list[(size_t) (top + i)];
            if (item.index == -2)      { --page; top = 0; rebuild(); }
            else if (item.index == -3) { ++page; top = 0; rebuild(); }
            else if (userSel)          proc.loadUser (item.name);
            else                       proc.loadRef ({ bank, cat, item.index });
        }
        repaint();
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (w.deltaY == 0.f) return;
        const int d = w.deltaY > 0.f ? 1 : -1;
        if (tab == 0) scroll (e.x >= 305, -d);
        else if (tab == 4) { const int s = stepAt (e.getPosition()); if (s >= 0) setStepNote (s, proc.performer.steps[s].load(), d); }
    }

private:
    static constexpr int kRows = 11, kRowH = 34;
    struct Cat { int kind, bank, cat; };          // kind: 0 category, 1 bank heading, 2 user presets
    struct Entry { int index; juce::String name; };

    static const std::vector<Cat>& cats()
    {
        static const std::vector<Cat> v = [] {
            std::vector<Cat> a;
            for (int c = 0; c < tr::numCategories (tr::bNexus); ++c) a.push_back ({ 0, tr::bNexus, c });   // the artwork's list
            a.push_back ({ 2, 0, 0 });                                                                     // ... and User
            for (int b = 0; b < tr::kNumBanks; ++b)
            {
                if (b == tr::bNexus) continue;
                a.push_back ({ 1, b, 0 });
                for (int c = 0; c < tr::numCategories (b); ++c) a.push_back ({ 0, b, c });
            }
            return a;
        }();
        return v;
    }
    static juce::String tabName (int i) { static const char* n[] = { "BROWSER", "ARPEGGIO", "MODULATION", "EFFECTS", "SEQUENCER", "PRESETS" }; return n[i]; }
    static juce::Rectangle<int> tabRect (int i)
    {
        static const int x[] = { 8, 151, 287, 426, 560, 692 }, w[] = { 140, 132, 135, 130, 127, 128 };
        return { x[i], 1, w[i], 36 };
    }
    static void text (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t, float size, juce::Justification j)
    {
        g.setColour (juce::Colours::white); g.setFont (juce::Font (size)); g.drawText (t, r, j, true);
    }
    static void box (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t, bool on, juce::Justification j)
    {
        g.setColour (juce::Colour (on ? 0xff7a22d8 : 0xff15205a)); g.fillRoundedRectangle (r.toFloat(), 7.f);
        g.setColour (juce::Colour (on ? 0xffe08bff : 0xff3aa8d8)); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 7.f, 1.2f);
        text (g, r.reduced (12, 0), t, 18.f, j);
    }
    void paintBrowser (juce::Graphics& g)
    {
        box (g, { 4, 80, 296, 34 }, overlay ? "Category  (close)" : "Category", false, juce::Justification::centredLeft);
        box (g, { 310, 80, 280, 34 }, "Preset  (library)", false, juce::Justification::centredLeft);
        for (int i = 0; i < kRows; ++i)
        {
            const int y = 124 + i * kRowH, c = catTop + i;
            if (c < (int) cats().size())
            {
                const auto r = cats()[(size_t) c];
                const juce::Rectangle<int> rr (4, y, 292, kRowH - 2);
                if (r.kind == 1)      text (g, rr, "- " + juce::String (tr::bankName (r.bank)) + " -", 14.f, juce::Justification::centred);
                else if (r.kind == 2) row (g, rr, "User", userSel);
                else                  row (g, rr, tr::categoryName (r.bank, r.cat), ! userSel && r.bank == bank && r.cat == cat);
            }
            if (top + i < (int) list.size())
            {
                const auto& it = list[(size_t) (top + i)];
                const bool cur = userSel ? proc.currentIsUser() && proc.currentName() == it.name
                                         : ! proc.currentIsUser() && proc.currentRef() == tr::Ref { bank, cat, it.index };
                row (g, { 310, y, 516, kRowH - 2 }, it.name, cur);
            }
        }
        if (list.empty()) text (g, { 310, 130, 516, 30 }, userSel ? "No user presets yet. Save one in PRESETS." : "No matches.", 16.f, juce::Justification::centred);
    }
    static void row (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t, bool on)
    {
        if (on) { g.setColour (juce::Colour (0xff7a22d8)); g.fillRoundedRectangle (r.toFloat(), 6.f); }
        text (g, r.reduced (14, 0), t, 18.f, juce::Justification::centredLeft);
    }
    // 100 presets per page; a search looks through the whole category (first 20000, up to 200 hits)
    void rebuild()
    {
        list.clear();
        const auto q = search.getText().trim();
        if (userSel)
        {
            for (auto& n : tr::UserLibrary::names()) if (q.isEmpty() || n.containsIgnoreCase (q)) list.push_back ({ 0, n });
        }
        else
        {
            const int total = tr::count (bank, cat);
            if (q.isNotEmpty() && q.containsOnly ("0123456789"))     // a number jumps straight to that preset
            {
                for (int i = juce::jlimit (0, juce::jmax (0, total - 1), q.getIntValue() - 1), end = juce::jmin (total, i + 100); i < end; ++i)
                    list.push_back ({ i, juce::String (tr::presetName ({ bank, cat, i })) });
            }
            else if (q.isNotEmpty())
            {
                for (int i = 0; i < juce::jmin (total, 20000) && list.size() < 200; ++i)
                {
                    const juce::String n (tr::presetName ({ bank, cat, i }));
                    if (n.containsIgnoreCase (q)) list.push_back ({ i, n });
                }
            }
            else
            {
                page = juce::jlimit (0, juce::jmax (0, (total - 1) / 100), page);
                if (page > 0) list.push_back ({ -2, "< Previous 100" });
                for (int i = page * 100; i < juce::jmin (total, page * 100 + 100); ++i) list.push_back ({ i, juce::String (tr::presetName ({ bank, cat, i })) });
                if (page * 100 + 100 < total) list.push_back ({ -3, "Next 100 >" });
            }
        }
        top = juce::jlimit (0, juce::jmax (0, (int) list.size() - kRows), top);
    }
    void scroll (bool right, int d)
    {
        if (right) top = juce::jlimit (0, juce::jmax (0, (int) list.size() - kRows), top + d);
        else catTop = juce::jlimit (0, juce::jmax (0, (int) cats().size() - kRows), catTop + d);
        repaint();
    }
    void follow()     // show the active preset
    {
        userSel = proc.currentIsUser();
        if (userSel) return;
        const auto r = proc.currentRef();
        bank = r.bank; cat = r.cat; page = r.idx / 100; top = 0;
        rebuild();
        for (int i = 0; i < (int) list.size(); ++i) if (list[(size_t) i].index == r.idx) top = juce::jlimit (0, juce::jmax (0, (int) list.size() - kRows), i / kRows * kRows);
        for (int i = 0; i < (int) cats().size(); ++i)
        {
            const auto c = cats()[(size_t) i];
            if (c.kind == 0 && c.bank == bank && c.cat == cat && (i < catTop || i >= catTop + kRows)) catTop = juce::jlimit (0, juce::jmax (0, (int) cats().size() - kRows), i - 2);
        }
    }
    void changeListenerCallback (juce::ChangeBroadcaster*) override
    {
        if (search.getText().isEmpty() && ! (userSel && ! proc.currentIsUser())) follow();
        rebuild(); repaint();
    }
    void timerCallback() override { if (tab == 4) repaint(); else repaint (0, 500, kW, 44); }

    // ---- controls for the other tabs ----
    void knob (const char* id, const juce::String& label, int x, int y)
    {
        auto* s = sliders.add (new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow));
        s->setName (label);
        s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
        addAndMakeVisible (s);
        s->setBounds (x, y, 100, 96);
        s->onDragStart = [this] { proc.beginEdit(); };
        sliderAtt.add (new juce::SliderParameterAttachment (*proc.apvts.getParameter (id), *s, nullptr));
    }
    void toggle (const char* id, const juce::String& label, int x, int y, int w)
    {
        auto* b = buttons.add (new juce::TextButton (label));
        b->setClickingTogglesState (true);
        b->setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff7a22d8));
        addAndMakeVisible (b); b->setBounds (x, y, w, 34);
        buttonAtt.add (new juce::ButtonParameterAttachment (*proc.apvts.getParameter (id), *b, nullptr));
    }
    void choice (const char* id, const juce::StringArray& names, int x, int y, int w)     // click to step through
    {
        auto* b = buttons.add (new juce::TextButton());
        addAndMakeVisible (b); b->setBounds (x, y, w, 34);
        auto* param = proc.apvts.getParameter (id);
        auto* att = choiceAtt.add (new juce::ParameterAttachment (*param, [b, names] (float v) { b->setButtonText (names[juce::roundToInt (v)]); }, nullptr));
        b->onClick = [att, param, names] { const int v = juce::roundToInt (param->convertFrom0to1 (param->getValue())); att->setValueAsCompleteGesture ((float) ((v + 1) % names.size())); };
        att->sendInitialUpdate();
    }
    void setTab (int t)
    {
        tab = t;
        sliderAtt.clear(); buttonAtt.clear(); choiceAtt.clear(); sliders.clear(); buttons.clear(); saveName.reset();
        search.setVisible (tab == 0);
        if (tab == 1)
        {
            toggle ("arpOn", "ARP ON", 190, 140, 110); toggle ("arpHold", "HOLD", 310, 140, 90);
            choice ("arpRate", { "1/4", "1/8", "1/16", "1/32" }, 410, 140, 90);
            choice ("arpPat", { "Up", "Down", "Ping Pong", "As Played", "Sin" }, 510, 140, 130);
            knob ("arpOct", "octaves", 210, 240); knob ("arpGate", "gate", 370, 240); knob ("bpm", "tempo", 530, 240);
        }
        else if (tab == 2)
        {
            knob ("lfoRate", "LFO rate", 100, 180); knob ("lfoDepth", "LFO depth", 240, 180); knob ("f1env", "filter env", 100, 320);
            knob ("f1res", "resonance", 240, 320); knob ("glide", "glide", 450, 180); knob ("f1cut", "cutoff", 590, 180);
            choice ("mono", { "Voice mode: Poly", "Voice mode: Mono", "Voice mode: Legato" }, 470, 340, 200);
        }
        else if (tab == 3)
        {
            const char* mix[] = { "chMix", "phMix", "dlyMix", "reverb", "flange", "dist", "crush", "ring", "trem", "autoPan" };
            const char* name[] = { "Chorus", "Phaser", "Delay", "Reverb", "Flanger", "Distortion", "Bitcrusher", "Ring Mod", "Tremolo", "Auto Pan" };
            const char* sw[] = { "chOn", "phOn", "dlyOn", "rvOn" };
            for (int i = 0; i < 10; ++i)
            {
                const int x = 60 + (i % 5) * 148, y = 142 + (i / 5) * 180;
                knob (mix[i], name[i], x, y);
                if (i < 4) toggle (sw[i], "on", x + 25, y + 102, 50);
            }
        }
        else if (tab == 4)
        {
            toggle ("seqOn", "RUN", 250, 128, 100);
            knob ("bpm", "tempo", 450, 126);
        }
        else if (tab == 5)
        {
            saveName = std::make_unique<juce::TextEditor>();
            saveName->setTextToShowWhenEmpty ("Preset name", juce::Colours::grey);
            addAndMakeVisible (*saveName); saveName->setBounds (180, 190, 340, 34);
            auto* save = buttons.add (new juce::TextButton ("Save"));
            addAndMakeVisible (save); save->setBounds (530, 190, 110, 34);
            save->onClick = [this, save] { const bool ok = proc.saveUser (saveName->getText().trim()); save->setButtonText (ok ? "Saved" : "Type a name"); };
            auto* lib = buttons.add (new juce::TextButton ("Open library (import / export / delete)"));
            addAndMakeVisible (lib); lib->setBounds (180, 260, 460, 34);
            lib->onClick = [this] { if (onLibrary) onLibrary(); };
        }
        repaint();
    }
    // ---- step sequencer: two rows of 8 ----
    static juce::Rectangle<int> stepRect (int i) { return { 30 + (i % 8) * 98, 260 + (i / 8) * 112, 88, 100 }; }
    static int stepAt (juce::Point<int> p) { for (int i = 0; i < 16; ++i) if (stepRect (i).contains (p)) return i; return -1; }
    void paintSteps (juce::Graphics& g)
    {
        for (int i = 0; i < 16; ++i)
        {
            const int v = proc.performer.steps[i].load(), note = v >= 0 ? v : -v - 1;
            box (g, stepRect (i), juce::MidiMessage::getMidiNoteName (note, true, true, 4), v >= 0, juce::Justification::centred);
            if (proc.performer.currentStep.load() == i) { g.setColour (juce::Colours::cyan); g.drawRoundedRectangle (stepRect (i).toFloat(), 7.f, 4.f); }
        }
        text (g, { 0, 480, kW, 20 }, "Click: step on / off.  Drag up / down or mouse wheel: change note.", 14.f, juce::Justification::centred);
    }
    void setStepNote (int i, int from, int delta)
    {
        const bool on = from >= 0;
        const int note = juce::jlimit (24, 96, (on ? from : -from - 1) + delta);
        proc.performer.steps[i].store (on ? note : -note - 1);
        repaint();
    }

    TranceProcessor& proc;
    juce::LookAndFeel_V4 look;
    juce::TextEditor search;
    std::unique_ptr<juce::TextEditor> saveName;
    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<juce::TextButton> buttons;
    juce::OwnedArray<juce::SliderParameterAttachment> sliderAtt;
    juce::OwnedArray<juce::ButtonParameterAttachment> buttonAtt;
    juce::OwnedArray<juce::ParameterAttachment> choiceAtt;
    std::vector<Entry> list;
    int bank = tr::bNexus, cat = 2, page = 0, top = 0, catTop = 0, dragged = 0, tab = 0, downStep = -1, downValue = 0;
    bool userSel = false;
};
