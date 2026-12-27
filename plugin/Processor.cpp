#include "Processor.h"
#include "Editor.h"
using namespace juce;

static AudioProcessorValueTreeState::ParameterLayout make()
{
    Maker m; m.choice ("ladder", "Ladder", [] { StringArray n; for (auto& l : spangle::ladders()) n.add (l.name); n.add ("Drawn by hand"); return n; }(), 1); m.choice ("way", "Direction", { "Up", "Down", "There and back", "Scattered" }, 0); m.number ("speed", "Speed", 4, 50, 20.4f, "a s", 1, 18); m.number ("length", "Length", 0, 10, 5); m.number ("slide", "Slide", 0, 10, 5); m.number ("scatter", "Scatter", 0, 10, 0);
    m.number ("linger", "Linger", 0, 10, 5); m.whole ("octave", "Octave", -4, 4, 0); m.number ("tune", "Tune", -12, 12, 0, "st", 2);
    m.whole ("throws", "Throws", 1, 8, 1); m.choice ("change", "Each Throw", { "The same", "Faster", "Another direction", "Next ladder" }, 0); m.number ("every", "Every", 0.1f, 6, 1.55f, "s", 2, 1.5f); m.choice ("everysync", "Every Step", BaseProcessor::stepNames (true), 0); m.toggle ("goon", "While Held", false); m.number ("under", "Note Beneath", 0, 10, 0); m.number ("wait", "Wait", 0, 2, 0, "s", 2);
    m.toggle ("echo", "Tape Echo", false); m.choice ("echosync", "Echo Step", BaseProcessor::stepNames (true), 0); m.number ("echotime", "Echo Time", 20, 2000, 440, "ms", 0, 400); m.number ("again", "Repeats", 0, 10, 4.5f); m.number ("echomuch", "Echo Amount", 0, 10, 4); m.number ("drive", "Tape Drive", 0, 10, 0); m.toggle ("plate", "Plate", true); m.number ("platetime", "Plate Length", 0.5f, 12, 1.8f, "s", 1, 4); m.number ("platemuch", "Plate Amount", 0, 10, 3.5f); m.number ("output", "Output", -24, 12, 0, "dB"); 
    m.number ("valve", "Valve", 0, 10, 0); m.number ("metal", "Metal", 0, 10, 0); m.whole ("drawnfrom", "Drawn From", 0, spangle::drawnLadder() - 1, spangle::Drawn().from); for (int i = 0; i < spangle::drawnSteps; ++i) m.number (("step" + String (i + 1)).toRawUTF8(), ("Drawn Step " + String (i + 1)).toRawUTF8(), -24, 60, (float) spangle::Drawn().semitones[(size_t) i], "st", 2); return std::move (m.layout);
}
SpangleProcessor::SpangleProcessor() : BaseProcessor ("Spangulator", make()) { for (size_t i = 0; i < drawn.size(); ++i) drawn[i] = state.getRawParameterValue ("step" + String ((int) i + 1)); }
String SpangleProcessor::ladderName (int i) { return i >= spangle::drawnLadder() ? String ("Drawn by hand") : String (spangle::ladders()[(size_t) jmax (0, i)].name); }
void SpangleProcessor::adopt()
{
    const int which = (int) value ("ladder"); if (which >= spangle::drawnLadder()) return; const auto set = [] (RangedAudioParameter& q, float v) { q.beginChangeGesture(); q.setValueNotifyingHost (q.convertTo0to1 (v)); q.endChangeGesture(); };
    const auto l = spangle::sixteen (which); for (int i = 0; i < spangle::drawnSteps; ++i) set (stepOf (i), (float) (12 * std::log2 (l.rungs[(size_t) i].ratio))); set (*state.getParameter ("drawnfrom"), (float) which); set (*state.getParameter ("ladder"), (float) spangle::drawnLadder());
}
const std::vector<Preset>& SpangleProcessor::presets() const
{
    static const std::vector<Preset> all { { "1 One cluster, as measured", { { "ladder", 0 } } }, { "2 Three clusters, as measured", { { "ladder", 0 }, { "throws", 3 }, { "change", 3 } } }, { "3 Four speeds, slow to fast", { { "ladder", 6 }, { "speed", 8.3 }, { "throws", 4 }, { "change", 1 }, { "every", 4.9 } } }, { "4 Up, down, there and back, scattered", { { "ladder", 6 }, { "throws", 4 }, { "change", 2 }, { "every", 2.35 } } }, { "5 Four ladders in tune", { { "ladder", 3 }, { "throws", 4 }, { "change", 3 }, { "every", 2.35 } } },
        { "6 Thrown off a held note", { { "ladder", 7 }, { "octave", 3 }, { "under", 8 }, { "wait", 0.85 }, { "platetime", 2.6 }, { "platemuch", 6 } } }, { "Never stops while held", { { "goon", 1 }, { "every", 0.75 }, { "ladder", 9 }, { "echo", 1 } } }, { "Dust", { { "ladder", 10 }, { "way", 3 }, { "scatter", 7 }, { "speed", 34 }, { "linger", 7 }, { "platemuch", 7 }, { "platetime", 5 } } }, { "Slow harmonics, falling", { { "ladder", 11 }, { "way", 1 }, { "speed", 9 }, { "echo", 1 }, { "platemuch", 6 } } }, { "Swooping", { { "slide", 10 }, { "speed", 13 }, { "length", 7 }, { "ladder", 3 } } }, { "Valve oscillators", { { "ladder", 1 }, { "valve", 7 }, { "echo", 1 }, { "echomuch", 3 } } }, { "Sheet metal", { { "ladder", 3 }, { "metal", 8 }, { "valve", 3 }, { "way", 2 }, { "linger", 6 }, { "platemuch", 6 }, { "platetime", 4 } } }, { "Drawn: over the hill", { { "ladder", 12 }, { "drawnfrom", 3 }, { "length", 5.7 }, { "step1", 0 }, { "step2", 3 }, { "step3", 7 }, { "step4", 10 }, { "step5", 14 }, { "step6", 15 }, { "step7", 15 }, { "step8", 14 }, { "step9", 10 }, { "step10", 7 }, { "step11", 3 }, { "step12", 0 }, { "throws", 2 }, { "valve", 2 } } } };
    return all;
}
spangle::Settings SpangleProcessor::settings() const
{
    spangle::Settings s; const auto ten = [&] (const char* id) { return value (id) / 10.0; }; s.ladder = (int) value ("ladder"); s.way = (int) value ("way"); s.pulse = 1 / value ("speed"); s.length = std::exp2 ((value ("length") - 5) / 2.5); s.slide = value ("slide") <= 5 ? value ("slide") / 5 : 1 + (value ("slide") - 5) * 0.6; s.scatter = ten ("scatter"); s.linger = std::exp2 ((value ("linger") - 5) / 2.5); s.octave = (int) value ("octave"); s.tune = value ("tune");
    s.throws = (int) value ("throws"); s.change = (int) value ("change"); const int e = (int) value ("everysync"); s.every = e == 0 ? value ("every") : stepSeconds (e - 1); s.goOn = value ("goon") > 0.5f; s.under = ten ("under"); s.wait = value ("wait"); const int step = (int) value ("echosync"); s.echo = value ("echo") > 0.5f ? ten ("echomuch") : 0; s.echoTime = step == 0 ? value ("echotime") / 1000 : stepSeconds (step - 1); s.again = ten ("again"); s.drive = 0.6 * ten ("drive");
    s.plate = value ("plate") > 0.5f ? ten ("platemuch") : 0; s.plateTime = value ("platetime"); s.output = Decibels::decibelsToGain (value ("output")); s.bend = std::pow (2.0, bendBy / 12); s.valve = ten ("valve"); s.metal = ten ("metal"); s.drawn.from = (int) value ("drawnfrom"); for (size_t i = 0; i < drawn.size(); ++i) s.drawn.semitones[i] = drawn[i]->load(); return s;
}
void SpangleProcessor::processBlock (AudioBuffer<float>& b, MidiBuffer& midi)
{
    ScopedNoDenormals none; const int total = b.getNumSamples(); if (total == 0) return; findTempo(); keys.processNextMidiBuffer (midi, 0, total, true); auto s = settings(); auto* l = b.getWritePointer (0); auto* r = b.getNumChannels() > 1 ? b.getWritePointer (1) : nullptr; auto next = midi.begin();
    const auto bend = [&] (double v) { bendBy = v; s.bend = std::pow (2.0, bendBy / 12); }; const auto on = [&] (int n, float v) { engine.on (n, v, s); lastKey = n; };
    const SpinLock::ScopedTryLockType lock (replayLock); auto* r1 = lock.isLocked() ? replay.get() : nullptr; if (r1 != nullptr && ! replaying) r1 = nullptr;
    const auto stop = [&] { if (r1 == nullptr) return; engine.allOff(); bend (0); replaying = false; r1 = nullptr; };
    if (r1 != nullptr && ! r1->started) { r1->started = true; engine.allOff(); } if (halt.exchange (false)) stop();
    const double each = 1 / getSampleRate();
    for (int i = 0; i < total; ++i)
    {
        for (; next != midi.end() && (*next).samplePosition <= i; ++next)
        {
            const auto m = (*next).getMessage();
            if (m.isNoteOn()) { stop(); recorder.key (true, m.getNoteNumber(), m.getFloatVelocity(), clock, 0, (float) bendBy); on (m.getNoteNumber(), m.getFloatVelocity()); }
            else if (m.isNoteOff()) { recorder.key (false, m.getNoteNumber(), 0, clock, 0, 0); if (r1 == nullptr) engine.off (m.getNoteNumber()); }
            else if (m.isPitchWheel()) { const double v = 2.0 * (m.getPitchWheelValue() - 8192) / 8192; stop(); bend (v); recorder.control (Phrase::bend, (float) v, clock); }
            else if (m.isAllNotesOff() || m.isAllSoundOff()) { stop(); recorder.allOff (clock); engine.allOff(); }
        }
        if (r1 != nullptr)
        {
            auto& q = *r1; for (; q.next < q.phrase.events.size() && q.phrase.events[q.next].at <= q.at; ++q.next) { const auto& e = q.phrase.events[q.next]; if (e.kind == Phrase::on) on (e.note, e.value); else if (e.kind == Phrase::off) engine.off (e.note); else if (e.kind == Phrase::bend) bend (e.value); }
            if (q.at < q.phrase.seconds) q.at += each; else { engine.letGo(); if (! engine.busy()) { bend (0); replaying = false; r1 = nullptr; } }                  // what was thrown is played out
        }
        clock += each; const auto y = engine.next (s); if (r != nullptr) { l[i] = (float) y.left; r[i] = (float) y.right; } else l[i] = (float) (0.5 * (y.left + y.right));
    }
    recorder.time (clock); engine.light(); level = jmax (b.getMagnitude (0, total), level * (float) std::exp (-total * each / 0.25));
    midi.clear(); for (int c = 2; c < b.getNumChannels(); ++c) b.clear (c, 0, total); int n = 0; engine.each ([&] (double hz, double loud, double) { if (n < dots) { now[(size_t) n].hz = (float) hz; now[(size_t) n++].loud = (float) loud; } }); for (; n < dots; ++n) now[(size_t) n].loud = 0;
}
void SpangleProcessor::playAgain()
{
    if (replaying) { halt = true; return; } auto q = std::make_unique<Replay>(); q->phrase = recorder.copy(); if (q->phrase.empty()) return;
    { const SpinLock::ScopedLockType lock (replayLock); std::swap (q, replay); halt = false; replaying = true; }
}
AudioBuffer<float> SpangleProcessor::rendered (const Phrase& p, double rate) const
{
    if (p.empty()) return {}; auto e = std::make_unique<spangle::Engine>(); e->prepare (rate); auto s = settings(); s.bend = 1;
    const int last = (int) (p.seconds * rate), most = last + (int) (rate * 90), patience = (int) (rate * (s.echo > 0 ? s.echoTime + 0.3 : s.plate > 0 ? 0.75 : 0.25)); AudioBuffer<float> y (2, most); auto *l = y.getWritePointer (0), *r = y.getWritePointer (1); size_t next = 0; int n = 0, quiet = 0;
    for (; n < most; ++n)
    {
        for (; next < p.events.size() && p.events[next].at * rate <= n; ++next) { const auto& v = p.events[next]; if (v.kind == Phrase::on) e->on (v.note, v.value, s); else if (v.kind == Phrase::off) e->off (v.note); else if (v.kind == Phrase::bend) s.bend = std::pow (2.0, v.value / 12); }
        if (n == last) e->letGo(); const auto o = e->next (s); l[n] = (float) o.left; r[n] = (float) o.right; if (n < last) continue; quiet = std::max (std::abs (o.left), std::abs (o.right)) < 0.0003 && (quiet > 0 || ! e->busy()) ? quiet + 1 : 0; if (quiet >= patience) break;
    }
    const bool cut = n >= most; n = jlimit (1, most, n - jmax (0, quiet - (int) (rate * 0.02))); y.setSize (2, n, true); const int fade = jmin (n, (int) (rate * (cut ? 2 : 0.05))); y.applyGainRamp (n - fade, fade, 1, 0); return y;
}
bool SpangleProcessor::writeWav (const File& f) const
{
    const auto y = rendered (recorder.copy(), 48000); if (y.getNumSamples() == 0 || ! f.getParentDirectory().createDirectory() || ! f.deleteFile()) return false; std::unique_ptr<OutputStream> out = f.createOutputStream(); if (out == nullptr) return false;
    WavAudioFormat wav; auto w = wav.createWriterFor (out, AudioFormatWriterOptions().withSampleRate (48000).withNumChannels (2).withBitsPerSample (24)); return w != nullptr && w->writeFromAudioSampleBuffer (y, 0, y.getNumSamples());
}
String SpangleProcessor::describe (int i) const
{
    if (! kept (i)) return "Empty"; const char* ways[] = { "", "down", "there and back", "scattered" }; StringArray s { ladderName (roundToInt (stored (i, "ladder"))).replace (", ", " ") }; s.add (ways[jlimit (0, 3, roundToInt (stored (i, "way")))]);
    if (stored (i, "goon") > 0.5f) s.add ("while held"); else if (const int n = roundToInt (stored (i, "throws")); n > 1) s.add (String (n) + " throws"); if (stored (i, "under") > 0) s.add ("note beneath"); for (auto* id : { "valve", "metal", "echo", "plate" }) if (stored (i, id) > (id[0] == 'v' || id[0] == 'm' ? 0.0f : 0.5f)) s.add (id); s.removeEmptyStrings(); return s.joinIntoString (", ");
}
AudioProcessorEditor* SpangleProcessor::createEditor() { return new SpangleEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SpangleProcessor(); }
