// Loads a VST3 as a host would, opens its window, and draws on the screen with Windows' own mouse messages. The pointer itself is not moved. Usage: host_test plugin.vst3
#include <juce_audio_processors/juce_audio_processors.h>
#include <cstdio>
#ifndef NOMINMAX
 #define NOMINMAX
#endif
#include <windows.h>
using namespace juce;
static int failures = 0;
static void check (bool ok, const juce::String& what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); failures += ! ok; }
static HWND deepest (HWND h) { for (HWND c; (c = GetWindow (h, GW_CHILD)) != nullptr;) h = c; return h; }
int main (int argc, char** argv)
{
    // On a desktop of its own, which is never shown: JUCE takes no click where another program's window is in the way, and this keeps out of the way of whoever is using the computer.
    if (argc < 2) return 2; const HDESK own = CreateDesktopW (L"SpangulatorTest", nullptr, nullptr, 0, GENERIC_ALL, nullptr); if (own == nullptr || ! SetThreadDesktop (own)) { std::printf ("FAIL  no desktop to test on\n"); return 1; }
    ScopedJuceInitialiser_GUI init;
    VST3PluginFormat format; OwnedArray<PluginDescription> found; format.findAllTypesForFile (found, juce::String::fromUTF8 (argv[1])); check (found.size() == 1 && found[0]->isInstrument, "scans as an instrument"); if (found.isEmpty()) return 1;
    juce::String error; auto plugin = format.createInstanceFromDescription (*found[0], 48000, 512, error); check (plugin != nullptr, "loads " + error); if (plugin == nullptr) return 1;
    const auto find = [&] (const char* name) { AudioProcessorParameter* p = nullptr; for (auto* q : plugin->getParameters()) if (q->getName (64) == name) p = q; check (p != nullptr, juce::String ("has ") + name); return p; };
    plugin->setRateAndBufferSizeDetails (48000, 512); plugin->prepareToPlay (48000, 512); auto *ladder = find ("Ladder"), *step = find ("Drawn Step 6"); if (ladder == nullptr || step == nullptr) return 1;
    AudioBuffer<float> b (jmax (2, plugin->getTotalNumOutputChannels()), 512); float peak = 0;
    const auto wait = [&] (int ms) { for (int t = 0; t < ms; t += 10) { MidiBuffer m; b.clear(); plugin->processBlock (b, m); peak = jmax (peak, b.getMagnitude (0, 512)); const auto end = GetTickCount64() + 10; do { MSG g; while (PeekMessageW (&g, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage (&g); DispatchMessageW (&g); } Sleep (1); } while (GetTickCount64() < end); } };
    struct Frame : DocumentWindow { Frame (AudioProcessorEditor* e) : DocumentWindow ("host test", Colours::black, closeButton) { setUsingNativeTitleBar (true); setContentOwned (e, true); setTopLeftPosition (60, 60); setVisible (true); } };
    { auto* e = plugin->createEditorAndMakeActive(); check (e != nullptr && e->getWidth() > 500, "its window opens"); if (e == nullptr) return 1; Frame w (e); wait (900);
      const HWND h = deepest ((HWND) w.getWindowHandle()); RECT r; GetClientRect (h, &r); const double k = r.right / 1100.0; std::printf ("      inner window %ld by %ld\n", r.right, r.bottom);
      const auto mouse = [&] (UINT what, double x, double y, bool down) { SendMessage (h, what, down ? MK_LBUTTON : 0, MAKELPARAM (roundToInt (x * k), roundToInt (y * k))); Sleep (12); };        // no other messages are let in during a gesture: while a button is down JUCE also looks where the real pointer is, which is elsewhere
      const float l0 = ladder->getValue(), s0 = step->getValue(); mouse (WM_MOUSEMOVE, 500, 180, false); peak = 0; mouse (WM_LBUTTONDOWN, 500, 180, true); mouse (WM_LBUTTONUP, 500, 180, false); wait (900); check (peak == 0 && std::abs (ladder->getValue() - l0) < 1e-4f, "a click on the screen does nothing");
      mouse (WM_MOUSEMOVE, 200, 100, false); mouse (WM_LBUTTONDOWN, 200, 100, true); for (int i = 1; i <= 40; ++i) mouse (WM_MOUSEMOVE, 200 + 15 * i, 100 + 4 * i, true); const float during = step->getValue(); mouse (WM_LBUTTONUP, 800, 260, false); wait (300);
      check (std::abs (ladder->getValue() - 1) < 1e-4f && std::abs (during - s0) > 0.01f && std::abs (step->getValue() - during) < 1e-4f, "a sweep across the screen draws the ladder: step 6 from " + step->getText (s0, 8) + " to " + step->getText (step->getValue(), 8)); check (peak == 0, "in silence"); mouse (WM_MOUSEMOVE, 968, 176, false); mouse (WM_LBUTTONDOWN, 968, 176, true); wait (900); mouse (WM_LBUTTONUP, 968, 176, false); check (peak > 0.03f, "and the red button plays it, peak " + juce::String (peak, 2)); }
    plugin->releaseResources(); std::printf ("\n%d failure(s)\n", failures); return failures != 0;
}
