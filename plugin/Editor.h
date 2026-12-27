#pragma once
#include "Processor.h"
#include "Art.h"

/** The dark screen. Each cluster is a stair, drawn in its own time from left to right and as high as its pitch; its steps light up as they sound. Before anything is thrown it shows, dimly, what a key would throw. Drawing across it moves the steps, which makes them the drawn ladder. It makes no sound: that is for the keys and the red button. */
class Screen : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Screen (SpangleProcessor&); void paint (juce::Graphics&) override; void look(); void mouseDown (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { over = -1; } void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    /** Where a step of a stair is; and which rung is at a place, -1 if none: the one in hand if it is there, or the nearest in height. */
    juce::Rectangle<float> tread (size_t stair, size_t step) const; int rungAt (juce::Point<float>, int inHand) const;
    struct Stair { double start = 0; std::vector<spangle::Step> steps; bool thrown = false, mine = true; std::array<float, 16> lit {}; }; std::vector<Stair> stairs; int alight() const; double low() const { return bottom; } double high() const { return ceiling; }
private:
    float across (double t) const; float heightOf (double hz) const; void plan (const spangle::Settings&, int key);
    SpangleProcessor& p; std::vector<Stair> planned; std::vector<double> made; int since = 0, keyShown = -1, inHand = -1, over = -1; bool drawing = false; std::array<bool, spangle::drawnSteps> touched {}; juce::Point<float> from; void move (juce::Point<float>, bool whole); double wait = 0, bottom = 1000, ceiling = 4000, seconds = 2, step = 0.1; bool settled = false, quicker = false;
};

/** The narrow strip beside it: the whole range of pitch. A press chooses where the clusters start, in silence. */
class Pitches : public juce::Component, public juce::SettableTooltipClient
{
public:
    Pitches (SpangleProcessor&, Screen&); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent& e) override { mouseDrag (e); } void mouseDrag (const juce::MouseEvent&) override;
    float heightOf (double hz) const { return (float) getHeight() * (1 - (float) (std::log2 (hz / 55) / 7.5)); } int keyAt (float y) const { return juce::jlimit (0, 127, juce::roundToInt (33 + 90 * (1 - y / (float) getHeight()))); }
private: SpangleProcessor& p; Screen& screen;
};

/** The big red button. It holds the last key down for as long as it is pressed. */
class Thrower : public juce::Button
{
public:
    explicit Thrower (SpangleProcessor& q) : juce::Button ("Throw"), p (q) { setMouseCursor (juce::MouseCursor::PointingHandCursor); } void paintButton (juce::Graphics&, bool, bool) override; void buttonStateChanged() override; bool hitTest (int x, int y) override { return juce::Point<int> (x - getWidth() / 2, y - getHeight() / 2).getDistanceFromOrigin() < 48; }
private: SpangleProcessor& p; art::Backdrop pushed; int held = -1;
};

/** One of the eight stores: a card with a small picture of its sound. */
class Card : public juce::Component, public juce::SettableTooltipClient
{
public:
    Card (SpangleProcessor&, int); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void refresh(); void choose (int);     // 1 keep, 2 clear, 3 use
private: SpangleProcessor& processor; const int index;
};

/** Drag it out of the window to take the sound along as a WAV file. */
class Handle : public juce::Component, public juce::SettableTooltipClient
{
public:
    void paint (juce::Graphics&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override { dragging = false; } std::function<juce::File()> make;
private: bool dragging = false;
};

class Tag : public juce::Button
{
public:
    explicit Tag (const juce::String& t, bool onPaper = false) : juce::Button (t), paper (onPaper) { setMouseCursor (juce::MouseCursor::PointingHandCursor); } void paintButton (juce::Graphics&, bool, bool) override;
private: const bool paper;
};

/** Words that open a page in the web browser. */
class Link : public juce::Button
{
public:
    Link (const juce::String& words, const juce::String& page) : juce::Button (words), address (page) { setTooltip (page); setMouseCursor (juce::MouseCursor::PointingHandCursor); onClick = [this] { address.launchInDefaultBrowser(); }; }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        const auto f = art::face (12, false, true); const auto r = getLocalBounds().toFloat().reduced (2, 0); g.setFont (f); g.setColour (over ? art::red : juce::Colour (0xff1f5a60)); g.drawText (getButtonText(), r, juce::Justification::centredLeft, true);
        g.fillRect (r.getX(), r.getCentreY() + 8, juce::jmin (r.getWidth(), juce::GlyphArrangement::getStringWidth (f, getButtonText())), 0.8f); if (hasKeyboardFocus (true)) { g.setColour (art::red); g.drawRect (getLocalBounds(), 1); }
    }
    const juce::URL address;
};

class About : public juce::Component
{
public:
    About(); void show(); void close() { setVisible (false); } void paint (juce::Graphics&) override; void resized() override; bool keyPressed (const juce::KeyPress&) override;
    void mouseDown (const juce::MouseEvent& e) override { if (! card().contains (e.position)) close(); } void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override {}
    Tag done { "Close", true }; juce::OwnedArray<Link> links;
private: juce::Rectangle<float> card() const { return getLocalBounds().toFloat().withSizeKeepingCentre (660, 500); } float source (int i) const { return card().getY() + 262 + 46 * (float) i; }
};

class SpangleEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int width = 1100, height = 662; static constexpr const char* reminder = "Press a key or the red button to throw a cluster"; explicit SpangleEditor (SpangleProcessor&); ~SpangleEditor() override { setLookAndFeel (nullptr); } void paint (juce::Graphics&) override; void resized() override; void timerCallback() override;
    Screen screen; Pitches pitches; Thrower thrower; juce::OwnedArray<Card> cards; juce::TextButton again { "Play again" }, keeper { "Keep this sound" }, saver { "Save as WAV..." }; Handle handle; Tag help { "Help" }, about { "About" }; About card;
    /** The PDF: inside the plugin's own folder, or beside the program that runs alone. A program is given to test this. */
    static juce::File manualFor (const juce::File& program);
    struct Control { std::unique_ptr<juce::Component> part; juce::String label; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> slider; std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> button; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> box; juce::String id; }; std::vector<Control> controls;
private:
    using State = juce::AudioProcessorValueTreeState; struct Group { juce::String title; juce::Rectangle<int> area; }; std::vector<Group> groups;
    void knob (int x, int y, const char* id, const char* label, const char* tip); void lever (int x, int y, int w, const char* id, const char* label, const char* tip); void choice (int x, int y, int w, const char* id, const char* label, const char* tip); void common (juce::Component&, juce::SettableTooltipClient&, const char* id, const char* tip); void add (Control c, const char* id) { c.id = id; controls.push_back (std::move (c)); }
    SpangleProcessor& p; art::Look style; art::Backdrop backdrop; juce::Component content; juce::ComboBox presets; juce::TooltipWindow tips { this, 700 }; juce::String said; int bar = -1, seen = -1, lamp = -1; std::unique_ptr<juce::FileChooser> chooser; void save(); void openManual(); juce::File inDocuments() const;
};
