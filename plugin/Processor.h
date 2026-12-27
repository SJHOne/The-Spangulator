#pragma once
#include "Base.h"
#include "Engine.h"
#include "Phrase.h"

class SpangleProcessor : public BaseProcessor
{
public:
    SpangleProcessor(); void prepareToPlay (double r, int) override { engine.prepare (r); bendBy = 0; } void reset() override { engine.reset(); } void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override; juce::AudioProcessorEditor* createEditor() override;
    const std::vector<Preset>& presets() const override; spangle::Settings settings() const;
    /** For the picture: the tones sounding, written by the audio thread. */
    std::atomic<float> level { 0 }; juce::String describe (int store) const; const spangle::Engine& picture() const { return engine; }
    /** The last phrase, played again with the sound as it is now; or as a WAV file, until every throw and echo is over. Another press, or any key, stops it. */
    void playAgain(); std::atomic<bool> replaying { false }; Recorder recorder; juce::AudioBuffer<float> rendered (const Phrase&, double rate) const; bool writeWav (const juce::File&) const;
    /** The drawn ladder: takes a copy of the one in use and makes it the drawn one; and moves a step. For the window. */
    void adopt(); juce::RangedAudioParameter& stepOf (int rung) const { return *state.getParameter ("step" + juce::String (rung + 1)); } static juce::String ladderName (int);
    struct Dot { std::atomic<float> hz { 0 }, loud { 0 }; }; static constexpr int dots = 32; std::array<Dot, dots> now; std::atomic<int> lastKey { 89 };
private:
    struct Replay { Phrase phrase; size_t next = 0; double at = 0; bool started = false; }; std::unique_ptr<Replay> replay; juce::SpinLock replayLock; std::atomic<bool> halt { false }; double clock = 0;
    std::array<std::atomic<float>*, spangle::drawnSteps> drawn {}; spangle::Engine engine; double bendBy = 0;
};
