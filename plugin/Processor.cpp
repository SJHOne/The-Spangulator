#include "Processor.h"
#include "Editor.h"
using namespace juce;

static AudioProcessorValueTreeState::ParameterLayout make()
{
    Maker m; m.choice ("ladder", "Ladder", [] { StringArray n; for (auto& l : spangle::ladders()) n.add (l.name); return n; }(), 1); m.choice ("way", "Direction", { "Up", "Down", "There and back", "Scattered" }, 0); m.number ("speed", "Speed", 4, 50, 20.4f, "a s", 1, 18); m.number ("length", "Length", 0, 10, 5); m.number ("slide", "Slide", 0, 10, 5); m.number ("scatter", "Scatter", 0, 10, 0);
    m.number ("linger", "Linger", 0, 10, 5); m.whole ("octave", "Octave", -4, 4, 0); m.number ("tune", "Tune", -12, 12, 0, "st", 2);
    m.whole ("throws", "Throws", 1, 8, 1); m.choice ("change", "Each Throw", { "The same", "Faster", "Another direction", "Next ladder" }, 0); m.number ("every", "Every", 0.1f, 6, 1.55f, "s", 2, 1.5f); m.choice ("everysync", "Every Step", BaseProcessor::stepNames (true), 0); m.toggle ("goon", "While Held", false); m.number ("under", "Note Beneath", 0, 10, 0); m.number ("wait", "Wait", 0, 2, 0, "s", 2);
    m.toggle ("echo", "Tape Echo", false); m.choice ("echosync", "Echo Step", BaseProcessor::stepNames (true), 0); m.number ("echotime", "Echo Time", 20, 2000, 440, "ms", 0, 400); m.number ("again", "Repeats", 0, 10, 4.5f); m.number ("echomuch", "Echo Amount", 0, 10, 4); m.number ("drive", "Tape Drive", 0, 10, 0); m.toggle ("plate", "Plate", true); m.number ("platetime", "Plate Length", 0.5f, 12, 1.8f, "s", 1, 4); m.number ("platemuch", "Plate Amount", 0, 10, 3.5f); m.number ("output", "Output", -24, 12, 0, "dB"); return std::move (m.layout);
}
SpangleProcessor::SpangleProcessor() : BaseProcessor ("Spangulator", make()) {}
const std::vector<Preset>& SpangleProcessor::presets() const
{
    static const std::vector<Preset> all { { "1 One cluster, as measured", { { "ladder", 0 } } }, { "2 Three clusters, as measured", { { "ladder", 0 }, { "throws", 3 }, { "change", 3 } } }, { "3 Four speeds, slow to fast", { { "ladder", 6 }, { "speed", 8.3 }, { "throws", 4 }, { "change", 1 }, { "every", 4.9 } } }, { "4 Up, down, there and back, scattered", { { "ladder", 6 }, { "throws", 4 }, { "change", 2 }, { "every", 2.35 } } }, { "5 Four ladders in tune", { { "ladder", 3 }, { "throws", 4 }, { "change", 3 }, { "every", 2.35 } } },
        { "6 Thrown off a held note", { { "ladder", 7 }, { "octave", 3 }, { "under", 8 }, { "wait", 0.85 }, { "platetime", 2.6 }, { "platemuch", 6 } } }, { "Never stops while held", { { "goon", 1 }, { "every", 0.75 }, { "ladder", 9 }, { "echo", 1 } } }, { "Dust", { { "ladder", 10 }, { "way", 3 }, { "scatter", 7 }, { "speed", 34 }, { "linger", 7 }, { "platemuch", 7 }, { "platetime", 5 } } }, { "Slow harmonics, falling", { { "ladder", 11 }, { "way", 1 }, { "speed", 9 }, { "echo", 1 }, { "platemuch", 6 } } }, { "Swooping", { { "slide", 10 }, { "speed", 13 }, { "length", 7 }, { "ladder", 3 } } } };
    return all;
}
spangle::Settings SpangleProcessor::settings() const
{
    spangle::Settings s; const auto ten = [&] (const char* id) { return value (id) / 10.0; }; s.ladder = (int) value ("ladder"); s.way = (int) value ("way"); s.pulse = 1 / value ("speed"); s.length = std::exp2 ((value ("length") - 5) / 2.5); s.slide = value ("slide") <= 5 ? value ("slide") / 5 : 1 + (value ("slide") - 5) * 0.6; s.scatter = ten ("scatter"); s.linger = std::exp2 ((value ("linger") - 5) / 2.5); s.octave = (int) value ("octave"); s.tune = value ("tune");
    s.throws = (int) value ("throws"); s.change = (int) value ("change"); const int e = (int) value ("everysync"); s.every = e == 0 ? value ("every") : stepSeconds (e - 1); s.goOn = value ("goon") > 0.5f; s.under = ten ("under"); s.wait = value ("wait"); const int step = (int) value ("echosync"); s.echo = value ("echo") > 0.5f ? ten ("echomuch") : 0; s.echoTime = step == 0 ? value ("echotime") / 1000 : stepSeconds (step - 1); s.again = ten ("again"); s.drive = 0.6 * ten ("drive");
    s.plate = value ("plate") > 0.5f ? ten ("platemuch") : 0; s.plateTime = value ("platetime"); s.output = Decibels::decibelsToGain (value ("output")); s.bend = std::pow (2.0, bendBy / 12); return s;
}
void SpangleProcessor::processBlock (AudioBuffer<float>& b, MidiBuffer& midi)
{
    ScopedNoDenormals none; const int total = b.getNumSamples(); if (total == 0) return; findTempo(); keys.processNextMidiBuffer (midi, 0, total, true); auto s = settings(); auto* l = b.getWritePointer (0); auto* r = b.getNumChannels() > 1 ? b.getWritePointer (1) : nullptr; auto next = midi.begin();
    for (int i = 0; i < total; ++i)
    {
        for (; next != midi.end() && (*next).samplePosition <= i; ++next) { const auto m = (*next).getMessage(); if (m.isNoteOn()) { engine.on (m.getNoteNumber(), m.getFloatVelocity(), s); lastKey = m.getNoteNumber(); } else if (m.isNoteOff()) engine.off (m.getNoteNumber()); else if (m.isPitchWheel()) { bendBy = 2.0 * (m.getPitchWheelValue() - 8192) / 8192; s.bend = std::pow (2.0, bendBy / 12); } else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allOff(); }
        const auto y = engine.next (s); if (r != nullptr) { l[i] = (float) y.left; r[i] = (float) y.right; } else l[i] = (float) (0.5 * (y.left + y.right));
    }
    midi.clear(); for (int c = 2; c < b.getNumChannels(); ++c) b.clear (c, 0, total); int n = 0; engine.each ([&] (double hz, double loud, double) { if (n < dots) { now[(size_t) n].hz = (float) hz; now[(size_t) n++].loud = (float) loud; } }); for (; n < dots; ++n) now[(size_t) n].loud = 0;
}
AudioProcessorEditor* SpangleProcessor::createEditor() { return new SpangleEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SpangleProcessor(); }
