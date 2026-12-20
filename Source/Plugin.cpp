// TRANCE VST3 / Standalone. Real DSP (SynthCore + FxChain) behind a full parameter set, factory programs and state saving.
// NOTE: written against JUCE 6.1.6 and NOT yet compiled by the author (no JUCE in the authoring sandbox); the DSP/glue it calls
// (Source/PluginEngine.h) is unit-tested with plain g++. The first GitHub Actions run is the first real compile.
#include <JuceHeader.h>
#include "PluginEngine.h"
#include <BinaryData.h>
#include <map>
#include <cmath>
#include <memory>
#include <functional>
#include <vector>
#include <atomic>
#include <windows.h>
#include <wrl.h>
#include "WebView2.h"
#include "WebView2EnvironmentOptions.h"
using Microsoft::WRL::ComPtr; using Microsoft::WRL::Callback; using Microsoft::WRL::Make;
// explicit using-declarations only: JUCE has its own Reverb/Random/etc., so no blanket `using namespace trance`
using trance::Engine; using trance::Kind; using trance::Spec; using trance::kNumParams;
using trance::specs; using trance::programs; using trance::programValues;

// ---- interface window: fixed 16:9-ish canvas, scaled with a zoom factor ----
static constexpr int   kBaseW = 1280, kBaseH = 742;   // interface size at 100% zoom (includes the 22px zoom bar)
static constexpr float kMinZoom = 0.30f, kMaxZoom = 2.00f;
static constexpr float kBootZoom = 0.60f;             // opens at 60% = 30% of the 0-200% zoom range (set 0.30f for a literal 30%)

// ---- one shared Edge WebView2 environment per process (created early, reused by every editor) ----
struct WvEnv {
  ComPtr<ICoreWebView2Environment> env;
  bool started = false, failed = false;
  HRESULT hr = S_OK;
  std::vector<std::function<void()>> waiters;
  void flush() { auto w = std::move(waiters); waiters.clear(); for (auto& f : w) f(); }
  void start() {
    if (started) return;
    started = true;
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    auto opts = Make<CoreWebView2EnvironmentOptions>();
    opts->put_AdditionalBrowserArguments(L"--disable-background-networking --disable-component-update --disable-sync --no-first-run");
    const juce::String udf = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("TranceWebView2").getFullPathName();
    HRESULT h = CreateCoreWebView2EnvironmentWithOptions(nullptr, udf.toWideCharPointer(), opts.Get(),
      Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
        [this](HRESULT r, ICoreWebView2Environment* e) -> HRESULT {
          if (SUCCEEDED(r) && e) env = e; else { failed = true; hr = r; }
          flush(); return S_OK; }).Get());
    if (FAILED(h)) { failed = true; hr = h; flush(); }
  }
  void whenReady(std::function<void()> f) {
    if (env || failed) { f(); return; }
    waiters.push_back(std::move(f)); start();
  }
};
static WvEnv& wvEnv() { static WvEnv* e = new WvEnv(); return *e; }   // intentionally never destroyed (safe at DLL unload)

class TranceProcessor : public juce::AudioProcessor {
public:
  TranceProcessor()
    : AudioProcessor(BusesProperties().withOutput("Out", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "TRANCE", createLayout()) {
    for (int i = 0; i < kNumParams; ++i) raw[i] = apvts.getRawParameterValue(specs()[i].id);
    juce::Timer::callAfterDelay(300, [] { wvEnv().start(); });   // pre-warm Edge so the editor opens fast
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
    keyState.processNextMidiBuffer(midi, 0, n, true);   // notes played in the interface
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

  juce::AudioProcessorEditor* createEditor() override;   // HTML interface hosted in WebView2 (defined below)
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
    auto state = apvts.copyState(); state.setProperty("program", currentProgram, nullptr); state.setProperty("zoom", (double) zoom.load(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary(*xml, dest);
  }
  void setStateInformation(const void* data, int size) override {
    restored = true;
    if (auto xml = getXmlFromBinary(data, size))
      if (xml->hasTagName(apvts.state.getType())) { auto s = juce::ValueTree::fromXml(*xml); currentProgram = (int)s.getProperty("program", 0); zoom = juce::jlimit(kMinZoom, kMaxZoom, (float)(double)s.getProperty("zoom", (double)kBootZoom)); apvts.replaceState(s); }
  }

  juce::MidiKeyboardState keyState;
  bool restored = false, fullApplied = false;
  std::atomic<float> zoom { kBootZoom };
  void fromUi(const juce::String& id, double v);   // interface -> engine parameter bridge
private:
  std::map<juce::String, double> ui;
  juce::AudioProcessorValueTreeState apvts;
  std::atomic<float>* raw[kNumParams] = {};
  Engine engine;
  int currentProgram = 0;
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TranceProcessor)
};

// ---- interface parameter bridge: HTML control id -> engine parameter (only controls the C++ engine has) ----
void TranceProcessor::fromUi(const juce::String& id, double v) {
  ui[id] = v;
  auto setV = [this](const char* pid, double x) { if (auto* p = apvts.getParameter(pid)) p->setValueNotifyingHost(p->convertTo0to1((float)x)); };
  auto get = [this](const char* k) { auto it = ui.find(k); return it == ui.end() ? 0.0 : it->second; };
  if (id == "o0t") setV("wave", v);
  else if (id == "o1t") setV("wave2", v);
  else if (id == "o1l") setV("osc2level", v);
  else if (id == "o1det") setV("osc2cents", v);
  else if (id == "uv") setV("unison", v);
  else if (id == "ud") setV("detune", v);
  else if (id == "vol") setV("master", v);
  else if (id == "sub") setV("sub", v);
  else if (id == "cut") setV("cutoff", 80.0 * std::pow(2.0, v * 7.0));
  else if (id == "res") setV("res", v);
  else if (id == "fe") setV("fenvamt", v * 5.0);
  else if (id == "a") setV("amp_a", 0.005 + v * 2.0);
  else if (id == "d") setV("amp_d", 0.05 + v * 3.0);
  else if (id == "s") setV("amp_s", v);
  else if (id == "r") setV("amp_r", 0.05 + v * 4.0);
  else if (id == "ftype") setV("ftype", v);
  else if (id == "lfo") setV("lforate", v);
  else if (id == "ld" || id == "lt") setV("lfocut", get("lt") == 0.0 ? get("ld") * 3.0 : 0.0);
  else if (id == "rev") { setV("rev_on", v > 0.005 ? 1 : 0); setV("rev_mix", v); }
  else if (id == "del") { setV("dly_on", v > 0.005 ? 1 : 0); setV("dly_mix", juce::jmin(1.0, v * 2.0)); }
  else if (id == "fp:Delay:time") setV("dly_time", v * 1000.0);
  else if (id == "fp:Delay:fb") setV("dly_fb", v);
  else if (id == "fp:Reverb:tone") setV("rev_damp", 1.0 - v);
  else if (id == "on:Chorus") setV("cho_on", v);
  else if (id == "mix:Chorus") setV("cho_mix", v);
  else if (id == "fp:Chorus:rate") setV("cho_rate", v);
  else if (id == "fp:Chorus:depth") setV("cho_depth", v * 6.0);
  else if (id == "on:Distortion") setV("sat_on", v);
  else if (id == "mix:Distortion") setV("sat_mix", v);
  else if (id == "fp:Distortion:drive") setV("sat_drive", 20.0 * std::log10(juce::jmax(1.0, v)));
  else if (id == "mono") setV("mono", v);
}

// ---- editor: the Trance HTML interface inside a Microsoft Edge WebView2 child window ----
// Notes played on the interface keys travel page -> shim.js -> handle() -> keyState -> processBlock (real engine sound).
// Window size = kBaseW x kBaseH * zoom. Zoom comes from the bar at the top of the page, the grip at the bottom right,
// or the host dragging the window edge (all keep the aspect ratio).
class TranceEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
  explicit TranceEditor(TranceProcessor& p) : AudioProcessorEditor(&p), proc(p), alive(std::make_shared<bool>(true)) {
    constrainer.setFixedAspectRatio((double) kBaseW / kBaseH);
    constrainer.setSizeLimits(juce::roundToInt(kBaseW * kMinZoom), juce::roundToInt(kBaseH * kMinZoom),
                              juce::roundToInt(kBaseW * kMaxZoom), juce::roundToInt(kBaseH * kMaxZoom));
    setConstrainer(&constrainer);
    setResizable(true, false);
    setZoomSize(proc.zoom.load());
  }
  ~TranceEditor() override {
    *alive = false;
    stopTimer();
    proc.keyState.allNotesOff(1);
    if (ctrl) ctrl->Close();
    ctrl = nullptr; wv = nullptr;
    if (child) DestroyWindow(child);
  }
  void paint(juce::Graphics& g) override {
    g.fillAll(juce::Colour(0xff07061a));
    if (!shown && !failed) {
      g.setColour(juce::Colour(0xff9d86ff));
      g.setFont(juce::Font((float) getHeight() * 0.14f, juce::Font::bold | juce::Font::italic));
      g.drawText("TRANCE", getLocalBounds(), juce::Justification::centred);
    }
    if (failed) { g.setColour(juce::Colours::white);
      g.drawFittedText("Trance needs the Microsoft Edge WebView2 Runtime (version 109 works on Windows 7/8). Please install it and reopen the plugin. (error 0x" + juce::String::toHexString((int) failHr) + ")", getLocalBounds().reduced(24), juce::Justification::centred, 4); }
  }
  void resized() override { fit(); }
  void parentHierarchyChanged() override { if (!child && getPeer() != nullptr) createChild(); }

private:
  TranceProcessor& proc;
  std::shared_ptr<bool> alive;
  juce::ComponentBoundsConstrainer constrainer;
  HWND child = nullptr;
  ComPtr<ICoreWebView2Controller> ctrl;
  ComPtr<ICoreWebView2> wv;
  bool failed = false, shown = false, pageReady = false;
  HRESULT failHr = S_OK;
  juce::Point<int> rsStartMouse; int rsStartW = 0;

  HWND parentHwnd() { auto* pr = getPeer(); return pr ? (HWND)pr->getNativeHandle() : nullptr; }

  void setZoomSize(float z) {
    z = juce::jlimit(kMinZoom, kMaxZoom, z);
    setSize(juce::roundToInt(kBaseW * z), juce::roundToInt(kBaseH * z));
  }
  void pushZoom() {
    if (!wv || !pageReady) return;
    const juce::String js = "window.__zoomUI&&window.__zoomUI(" + juce::String((double) proc.zoom.load(), 3) + ")";
    wv->ExecuteScript(js.toWideCharPointer(), nullptr);
  }
  void fit() {
    proc.zoom = juce::jlimit(kMinZoom, kMaxZoom, (float) getWidth() / (float) kBaseW);
    HWND par = parentHwnd(); if (!child || !par) return;
    RECT r; GetClientRect(par, &r);
    const int w = r.right - r.left, h = r.bottom - r.top;
    SetWindowPos(child, HWND_TOP, 0, 0, w, h, SWP_NOACTIVATE);
    if (ctrl) {
      RECT c; GetClientRect(child, &c); ctrl->put_Bounds(c);
      double scale = 1.0; ComPtr<ICoreWebView2Controller3> c3;
      if (SUCCEEDED(ctrl.As(&c3)) && c3) c3->get_RasterizationScale(&scale);
      if (scale < 0.1) scale = 1.0;
      ctrl->put_ZoomFactor(juce::jlimit(0.2, 3.0, (double) w / ((double) kBaseW * scale)));   // page layout stays kBaseW CSS px wide
    }
    pushZoom();
  }
  void showPage() {
    if (shown) return;
    shown = true;
    if (child) ShowWindow(child, SW_SHOWNA);
    if (ctrl) ctrl->put_IsVisible(TRUE);
    fit(); repaint();
  }
  void createChild() {
    HWND par = parentHwnd(); if (!par) return;
    child = CreateWindowExW(0, L"STATIC", nullptr, WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, 0, 0, 10, 10, par, nullptr, GetModuleHandleW(nullptr), nullptr);   // hidden until the page is ready
    fit();
    startWebView();
  }
  void fail(HRESULT hr = E_FAIL) { failed = true; failHr = hr; repaint(); }

  // drag-resize from the grip in the page: follow the mouse while the left button is down
  void startResize() { rsStartMouse = juce::Desktop::getInstance().getMousePosition(); rsStartW = getWidth(); startTimerHz(60); }
  void timerCallback() override {
    if (!juce::ModifierKeys::getCurrentModifiersRealtime().isLeftButtonDown()) { stopTimer(); return; }
    const auto m = juce::Desktop::getInstance().getMousePosition();
    const double aspect = (double) kBaseW / kBaseH;
    const double dx = m.x - rsStartMouse.x, dy = m.y - rsStartMouse.y;
    const int w = juce::jlimit(juce::roundToInt(kBaseW * kMinZoom), juce::roundToInt(kBaseW * kMaxZoom), rsStartW + juce::roundToInt((dx + dy * aspect) * 0.5));
    if (w != getWidth()) setSize(w, juce::roundToInt(w / aspect));
  }

  void handle(const juce::String& js) {
    auto v = juce::JSON::parse(js);
    auto* o = v.getDynamicObject(); if (!o) return;
    const auto t = o->getProperty("t").toString();
    if (t == "on") proc.keyState.noteOn(1, (int)o->getProperty("n"), 0.8f);
    else if (t == "off") proc.keyState.noteOff(1, (int)o->getProperty("n"), 0.f);
    else if (t == "p") proc.fromUi(o->getProperty("id").toString(), (double)o->getProperty("v"));
    else if (t == "full" && !proc.restored && !proc.fullApplied) {
      proc.fullApplied = true;
      if (auto* vals = o->getProperty("vals").getDynamicObject())
        for (auto& nv : vals->getProperties()) proc.fromUi(nv.name.toString(), (double)nv.value);
    }
    else if (t == "zoom") setZoomSize((float)(double)o->getProperty("z"));
    else if (t == "zoomReset") setZoomSize(kBootZoom);
    else if (t == "rsStart") startResize();
    else if (t == "rsEnd") stopTimer();
    else if (t == "ready") { pageReady = true; pushZoom(); }
  }

  void startWebView() {
    auto a = alive;
    wvEnv().whenReady([this, a] {
      if (!*a) return;
      auto& e = wvEnv();
      if (e.failed || !e.env) { fail(e.hr); return; }
      HRESULT h0 = e.env->CreateCoreWebView2Controller(child, Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
        [this, a](HRESULT r2, ICoreWebView2Controller* c) -> HRESULT {
          if (!*a) return S_OK;
          if (FAILED(r2) || !c) { fail(r2); return S_OK; }
          ctrl = c; ctrl->get_CoreWebView2(&wv);
          ctrl->put_IsVisible(FALSE);
          ComPtr<ICoreWebView2Controller2> c2;
          if (SUCCEEDED(ctrl.As(&c2)) && c2) { COREWEBVIEW2_COLOR col = { 255, 7, 6, 26 }; c2->put_DefaultBackgroundColor(col); }
          ComPtr<ICoreWebView2Settings> st;
          if (SUCCEEDED(wv->get_Settings(&st)) && st) {
            st->put_AreDefaultContextMenusEnabled(FALSE); st->put_AreDevToolsEnabled(FALSE);
            st->put_IsStatusBarEnabled(FALSE); st->put_IsZoomControlEnabled(FALSE); st->put_IsBuiltInErrorPageEnabled(FALSE);
          }
          fit();
          EventRegistrationToken tk, tk2;
          wv->add_WebMessageReceived(Callback<ICoreWebView2WebMessageReceivedEventHandler>(
            [this, a](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) -> HRESULT {
              if (!*a) return S_OK;
              LPWSTR s = nullptr;
              if (SUCCEEDED(args->TryGetWebMessageAsString(&s)) && s) { juce::String js(s); CoTaskMemFree(s); handle(js); }
              return S_OK; }).Get(), &tk);
          wv->add_NavigationCompleted(Callback<ICoreWebView2NavigationCompletedEventHandler>(
            [this, a](ICoreWebView2*, ICoreWebView2NavigationCompletedEventArgs*) -> HRESULT {
              if (*a) showPage();
              return S_OK; }).Get(), &tk2);
          const juce::String shim = juce::String::fromUTF8(BinaryData::shim_js, BinaryData::shim_jsSize);
          wv->AddScriptToExecuteOnDocumentCreated(shim.toWideCharPointer(),
            Callback<ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler>(
              [this, a](HRESULT, PCWSTR) -> HRESULT {
                if (!*a) return S_OK;
                const juce::String html = juce::String::fromUTF8(BinaryData::ui_html, BinaryData::ui_htmlSize);
                wv->NavigateToString(html.toWideCharPointer());
                return S_OK; }).Get());
          juce::Timer::callAfterDelay(2500, [this, a] { if (*a) showPage(); });   // never stay hidden
          return S_OK; }).Get());
      if (FAILED(h0)) fail(h0);
    });
    juce::Timer::callAfterDelay(10000, [this, a] { if (*a && !ctrl && !failed) fail(HRESULT_FROM_WIN32(ERROR_TIMEOUT)); });
  }
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TranceEditor)
};

juce::AudioProcessorEditor* TranceProcessor::createEditor() { return new TranceEditor(*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TranceProcessor(); }
