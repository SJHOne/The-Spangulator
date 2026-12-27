#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

/** Titled groups of controls, made from the parameters' own names: a dial for a number, a button for a switch, a list for a choice. */
class Panel : public juce::Component
{
public:
    struct Group { juce::String title; int column, row, across; std::vector<const char*> ids; };
    struct Look : juce::LookAndFeel_V4
    {
        juce::Colour ink, accent; Look (juce::Colour i, juce::Colour a) : ink (i), accent (a)
        {
            setColour (juce::Slider::textBoxTextColourId, i); setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack); setColour (juce::Label::textColourId, i); setColour (juce::ToggleButton::textColourId, i); setColour (juce::ToggleButton::tickColourId, a.darker (0.2f)); setColour (juce::ToggleButton::tickDisabledColourId, i.withAlpha (0.5f));
            setColour (juce::ComboBox::backgroundColourId, juce::Colours::white.withAlpha (0.75f)); setColour (juce::ComboBox::textColourId, i); setColour (juce::ComboBox::outlineColourId, i.withAlpha (0.3f)); setColour (juce::ComboBox::arrowColourId, i);
        }
        void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float at, float from, float to, juce::Slider& s) override
        {
            const auto c = juce::Rectangle<int> (x, y, w, h).toFloat().getCentre(); const float r = juce::jmin (w, h) * 0.5f - 4, a = from + at * (to - from); g.setOpacity (s.isEnabled() ? 1.0f : 0.4f);
            juce::Path t; t.addCentredArc (c.x, c.y, r, r, 0, from, to, true); g.setColour (ink.withAlpha (0.2f)); g.strokePath (t, juce::PathStrokeType (3)); juce::Path v; v.addCentredArc (c.x, c.y, r, r, 0, from, a, true); g.setColour (accent); g.strokePath (v, juce::PathStrokeType (3));
            g.setColour (ink); g.fillEllipse (juce::Rectangle<float> (2 * r - 9, 2 * r - 9).withCentre (c)); g.setColour (juce::Colours::white); g.drawLine ({ c.getPointOnCircumference (r * 0.2f, a), c.getPointOnCircumference (r - 6, a) }, 2.2f);
        }
    };
    Panel (juce::AudioProcessorValueTreeState& s, std::vector<Group> g, juce::Colour ink, juce::Colour accent, juce::Colour paper) : look (ink, accent), sheet (paper), groups (std::move (g))
    {
        setLookAndFeel (&look);
        for (auto& group : groups) for (auto* id : group.ids)
        {
            auto* p = s.getParameter (id); jassert (p != nullptr); auto& it = *items.emplace_back (std::make_unique<Item>()); it.id = id; it.name.setText (p->getName (40), juce::dontSendNotification); it.name.setJustificationType (juce::Justification::centred); it.name.setFont (juce::FontOptions (12.5f)); it.name.setMinimumHorizontalScale (0.75f);
            if (dynamic_cast<juce::AudioParameterBool*> (p)) { it.button = std::make_unique<juce::ToggleButton> (p->getName (40)); addAndMakeVisible (*it.button); it.b = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, id, *it.button); }
            else if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (p)) { it.list = std::make_unique<juce::ComboBox>(); it.list->addItemList (c->choices, 1); it.list->setTitle (p->getName (40)); addAndMakeVisible (*it.list); addAndMakeVisible (it.name); it.c = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, id, *it.list); }
            else { it.dial = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow); it.dial->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 16); it.dial->setTitle (p->getName (40)); addAndMakeVisible (*it.dial); addAndMakeVisible (it.name); it.d = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, id, *it.dial); it.dial->setTextValueSuffix (p->getLabel().isEmpty() ? juce::String() : " " + p->getLabel()); it.dial->setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue())); }
        }
        sendLookAndFeelChange();                        // the dials' number boxes were made before they had these colours
    }
    ~Panel() override { setLookAndFeel (nullptr); }
    /** The space for one control. */
    static constexpr int wide = 76, tall = 96, gap = 8, head = 22;
    void resized() override { size_t n = 0; for (auto& g : groups) { auto r = area (g); r.removeFromTop (head); r.reduce (4, 0); float parts = 0; for (size_t i = 0; i < g.ids.size(); ++i) parts += items[n + i]->list ? 1.6f : 1.0f; const float each = (float) r.getWidth() / juce::jmax (1.0f, parts); for (size_t i = 0; i < g.ids.size(); ++i) { auto& it = *items[n++]; auto c = r.removeFromLeft ((int) (each * (it.list ? 1.6f : 1.0f))).reduced (1, 0); if (it.button) it.button->setBounds (c.withSizeKeepingCentre (c.getWidth(), 26)); else { it.name.setBounds (c.removeFromTop (17)); if (it.dial) it.dial->setBounds (c.withTrimmedBottom (3)); else it.list->setBounds (c.withSizeKeepingCentre (c.getWidth() - 4, 25)); } } } }
    void paint (juce::Graphics& g) override { for (auto& q : groups) { const auto r = area (q).toFloat(); g.setColour (sheet); g.fillRoundedRectangle (r, 7); g.setColour (look.ink.withAlpha (0.25f)); g.drawRoundedRectangle (r.reduced (0.5f), 7, 1); g.setColour (look.ink); g.setFont (juce::FontOptions (14.0f, juce::Font::bold)); g.drawText (q.title, r.withHeight ((float) head).reduced (9, 0), juce::Justification::centredLeft); } }
    Look look;
private:
    struct Item { juce::String id; juce::Label name; std::unique_ptr<juce::Slider> dial; std::unique_ptr<juce::ToggleButton> button; std::unique_ptr<juce::ComboBox> list; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> d; std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> b; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> c; };
    static juce::Rectangle<int> area (const Group& g) { return { g.column * wide, g.row * (head + tall + gap), g.across * wide - gap, head + tall }; }
    juce::Colour sheet; std::vector<Group> groups; std::vector<std::unique_ptr<Item>> items;
};

/** Parameters, in one line each. */
struct Maker
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    void number (const char* id, const char* name, float lo, float hi, float def, const char* unit = "", int places = 1, float middle = 0) { juce::NormalisableRange<float> r (lo, hi); if (middle > 0) r.setSkewForCentre (middle); layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID (id, 1), name, r, def, juce::AudioParameterFloatAttributes().withLabel (unit).withStringFromValueFunction ([places] (float v, int) { return places > 0 ? juce::String (v, places) : juce::String (juce::roundToInt (v)); }))); }
    void toggle (const char* id, const char* name, bool on) { layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID (id, 1), name, on)); }
    void choice (const char* id, const char* name, juce::StringArray of, int def) { layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID (id, 1), name, of, def)); }
    void whole (const char* id, const char* name, int lo, int hi, int def) { layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID (id, 1), name, lo, hi, def)); }
};
struct Preset { const char* name; std::vector<std::pair<const char*, double>> values; };

/** What both instruments' processors share: presets, saving, the song's tempo, and notes from the window. */
class BaseProcessor : public juce::AudioProcessor
{
public:
    BaseProcessor (const char* tag, juce::AudioProcessorValueTreeState::ParameterLayout l) : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo())), state (*this, nullptr, tag, std::move (l)) {}
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { const auto& s = l.getMainOutputChannelSet(); return l.inputBuses.isEmpty() && (s == juce::AudioChannelSet::mono() || s == juce::AudioChannelSet::stereo()); }
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; }
    /** The mouse can start a sound when nothing is playing, so a host must never put it to sleep. */
    double getTailLengthSeconds() const override { return std::numeric_limits<double>::infinity(); }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& b) override { if (auto x = state.copyState().createXml()) copyXmlToBinary (*x, b); }
    void setStateInformation (const void* d, int n) override { if (auto x = getXmlFromBinary (d, n); x != nullptr && x->hasTagName (state.state.getType())) state.replaceState (juce::ValueTree::fromXml (*x)); }
    virtual const std::vector<Preset>& presets() const = 0;
    void usePreset (int i)
    {
        if (! juce::isPositiveAndBelow (i, (int) presets().size())) return;
        for (auto* raw : getParameters()) if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (raw)) { if (p->getParameterID() == "output") continue; float v = p->getDefaultValue(); for (auto& [id, plain] : presets()[(size_t) i].values) if (p->getParameterID() == id) v = p->convertTo0to1 ((float) plain); if (std::abs (v - p->getValue()) > 1e-6f) { p->beginChangeGesture(); p->setValueNotifyingHost (v); p->endChangeGesture(); } }
    }
    float value (const char* id) const { return state.getRawParameterValue (id)->load(); }
    juce::AudioProcessorValueTreeState state; juce::MidiKeyboardState keys;
    static juce::StringArray stepNames (bool free) { juce::StringArray s { "1/32", "1/16 triplet", "1/16", "1/8 triplet", "1/8", "1/8 dotted", "1/4", "1/4 dotted", "1/2", "1 bar" }; if (free) s.insert (0, "Free"); return s; }
protected:
    double stepSeconds (int i) const { static const double b[] = { 0.125, 1 / 6.0, 0.25, 1 / 3.0, 0.5, 0.75, 1, 1.5, 2, 4 }; return b[juce::jlimit (0, 9, i)] * 60 / tempo; }
    void findTempo() { if (auto* h = getPlayHead()) if (const auto p = h->getPosition()) if (const auto b = p->getBpm()) if (*b > 1) tempo = *b; }
    std::atomic<double> tempo { 120 };
};
