#include "Editor.h"
using namespace juce;
static const Colour ink (0xff20242c), glow (0xff9fd8ff), brass (0xffc08a2e);

void Screen::look() { for (auto& m : trail) m.x -= 3; trail.erase (std::remove_if (trail.begin(), trail.end(), [] (const Mark& m) { return m.x < -5; }), trail.end()); for (auto& d : p.now) if (d.loud > 0.01f && trail.size() < 6000) trail.push_back ({ (float) getWidth() - 14, d.hz, d.loud }); repaint(); }
void Screen::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); g.setColour (Colour (0xff0c1016)); g.fillRoundedRectangle (r, 9); g.setColour (glow.withAlpha (0.10f)); for (int k = 36; k <= 108; k += 12) { const float y = heightOf (MidiMessage::getMidiNoteInHertz (k)); g.drawHorizontalLine ((int) y, 34, r.getWidth() - 8); }
    g.setFont (FontOptions (11.0f)); g.setColour (glow.withAlpha (0.5f)); for (int k = 36; k <= 108; k += 12) g.drawText (MidiMessage::getMidiNoteName (k, true, true, 3), 7, (int) heightOf (MidiMessage::getMidiNoteInHertz (k)) - 7, 28, 14, Justification::left);
    for (auto& m : trail) { const float v = jlimit (0.0f, 1.0f, std::pow (m.loud, 0.5f)), y = heightOf (m.hz); g.setColour (glow.withAlpha (0.18f * v)); g.fillEllipse (m.x - 6, y - 6, 12, 12); g.setColour (glow.interpolatedWith (Colours::white, v).withAlpha (0.25f + 0.75f * v)); g.fillEllipse (m.x - 2, y - 2, 4, 4); }
    if (trail.empty()) { g.setColour (glow.withAlpha (0.7f)); g.setFont (FontOptions (15.0f)); g.drawText ("Press a key, or press here, to throw a cluster", r, Justification::centred); }
}
void Screen::mouseDown (const MouseEvent& e) { held = keyAt (e.position.y) - 12 * (int) p.value ("octave"); held = jlimit (0, 127, held); p.keys.noteOn (1, held, 0.8f); }
void Screen::mouseUp (const MouseEvent&) { if (held >= 0) p.keys.noteOff (1, held, 0); held = -1; }

SpangleEditor::SpangleEditor (SpangleProcessor& q) : AudioProcessorEditor (q), p (q), screen (q), panel (q.state, {
    { "Cluster", 0, 0, 12, { "ladder", "way", "speed", "length", "slide", "scatter", "linger", "octave", "tune" } }, { "Throws", 0, 1, 12, { "throws", "change", "every", "everysync", "goon", "under", "wait" } }, { "Tape echo", 0, 2, 7, { "echo", "echosync", "echotime", "again", "echomuch", "drive" } }, { "Plate", 7, 2, 5, { "plate", "platetime", "platemuch", "output" } } }, ink, brass, Colour (0x70ffffff))
{
    addAndMakeVisible (all); all.setInterceptsMouseClicks (false, true); all.addAndMakeVisible (screen); all.addAndMakeVisible (panel); all.addAndMakeVisible (list); list.setTextWhenNothingSelected ("Presets"); list.setTitle ("Presets"); list.setLookAndFeel (&panel.look); int i = 0; for (auto& s : p.presets()) list.addItem (s.name, ++i); list.onChange = [this] { p.usePreset (list.getSelectedId() - 1); };
    setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) width / height); setResizeLimits (width * 2 / 3, height * 2 / 3, width * 2, height * 2); setSize (width, height); startTimerHz (40);
}
void SpangleEditor::paint (Graphics& g) { g.fillAll (Colour (0xffb9bec4)); g.addTransform (AffineTransform::scale ((float) getWidth() / width)); g.setColour (ink); g.setFont (FontOptions (25.0f, Font::bold)); g.drawText ("The Spangulator", 18, 10, 300, 30, Justification::left); }
void SpangleEditor::resized() { all.setTransform (AffineTransform::scale ((float) getWidth() / width)); all.setBounds (0, 0, width, height); list.setBounds (606, 11, 320, 28); screen.setBounds (18, 48, width - 36, 196); panel.setBounds (18, 256, 12 * Panel::wide, 3 * (Panel::head + Panel::tall + Panel::gap)); }
