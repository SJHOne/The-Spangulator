#pragma once
#include "Panel.h"
#include "Engine.h"

class SpangleProcessor : public BaseProcessor
{
public:
    SpangleProcessor(); void prepareToPlay (double r, int) override { engine.prepare (r); bendBy = 0; } void reset() override { engine.reset(); } void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override; juce::AudioProcessorEditor* createEditor() override;
    const std::vector<Preset>& presets() const override; spangle::Settings settings() const;
    /** For the picture: the tones sounding, written by the audio thread. */
    struct Dot { std::atomic<float> hz { 0 }, loud { 0 }; }; static constexpr int dots = 32; std::array<Dot, dots> now; std::atomic<int> lastKey { 89 };
private:
    spangle::Engine engine; double bendBy = 0;
};
