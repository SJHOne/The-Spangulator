#pragma once
#include "Processor.h"

/** A dark screen where the tones pass from right to left as they sound. Pressing on it throws a cluster that starts at that height. */
class Screen : public juce::Component
{
public:
    explicit Screen (SpangleProcessor& q) : p (q) { setTitle ("Throw"); } void paint (juce::Graphics&) override; void look(); void mouseDown (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    float heightOf (double hz) const { return (float) getHeight() * (1 - (float) (std::log2 (hz / 110) / 6.5)); } int keyAt (float y) const { return juce::jlimit (24, 115, juce::roundToInt (69 + 12 * std::log2 (110 * std::pow (2.0, 6.5 * (1 - y / (float) getHeight())) / 440))); }
    int seen() const { return (int) trail.size(); }
private: SpangleProcessor& p; struct Mark { float x, hz, loud; }; std::vector<Mark> trail; int held = -1;
};
class SpangleEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int width = 944, height = 640; explicit SpangleEditor (SpangleProcessor&); ~SpangleEditor() override { list.setLookAndFeel (nullptr); } void paint (juce::Graphics&) override; void resized() override; void timerCallback() override { screen.look(); }
    SpangleProcessor& p; juce::Component all; Screen screen; Panel panel; juce::ComboBox list;
};
