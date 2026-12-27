#include "Editor.h"
using namespace juce;
static const Colour glow (0xff9fd8ff), glass (0xff0a0f16);
static double hertz (double key) { return 440 * std::pow (2.0, (key - 69) / 12); }

// The screen.
Screen::Screen (SpangleProcessor& q) : p (q) { setTitle ("Screen"); setTooltip ("Drag the steps up and down, or draw across them all. With Shift they keep to whole semitones. The red button plays them"); setMouseCursor (MouseCursor::CrosshairCursor); }
float Screen::across (double t) const { return 34 + (float) (t / seconds) * ((float) getWidth() - 48); }
float Screen::heightOf (double hz) const { return (float) getHeight() - 14 - (float) (std::log2 (hz / bottom) / std::log2 (ceiling / bottom)) * ((float) getHeight() - 28); }
int Screen::alight() const { int n = 0; for (auto& s : stairs) for (float v : s.lit) n += v > 0.05f; return n; }
void Screen::plan (const spangle::Settings& s, int key)
{
    planned.clear(); spangle::Random chance; double due = 0; const int n = s.goOn ? 4 : s.throws; for (int t = 0; t < n; ++t) { Stair q; q.start = due; q.mine = t == 0 || s.change != spangle::nextLadder; spangle::cluster (hertz (key + 12 * s.octave + s.tune), s.ladder, t, s, chance, &q.steps); planned.push_back (std::move (q)); due += s.every * (s.change == spangle::faster ? std::pow (0.72, t) : 1); }
}
void Screen::look()
{
    const auto s = p.settings(); const int key = p.lastKey; const auto& e = p.picture(); std::vector<double> now { (double) s.ladder, (double) s.way, s.pulse, s.length, (double) s.octave, s.tune, (double) s.throws, (double) s.change, s.every, (double) s.goOn, s.wait }; if (s.ladder == spangle::drawnLadder()) { now.push_back (s.drawn.from); now.insert (now.end(), s.drawn.semitones.begin(), s.drawn.semitones.end()); }
    if (now != made) { if (! made.empty()) since = e.latest; made = now; plan (s, key); keyShown = key; } else if (key != keyShown) { keyShown = key; plan (s, key); }
    auto was = std::move (stairs); stairs = planned; int newest = -1; for (auto& f : e.flights) if (f.serial > since) newest = jmax (newest, f.turn.load());
    for (auto& f : e.flights)
    {
        const int turn = f.turn.load (std::memory_order_acquire); if (turn < 0 || f.serial <= since || (s.goOn && turn <= newest - 4)) continue; const size_t at = (size_t) (s.goOn ? turn % 4 : turn); if (at >= stairs.size()) continue; auto& q = stairs[at]; const int n = jlimit (0, 16, f.count.load()); q.steps.clear(); q.thrown = true; if (! s.goOn) q.start = f.start;
        for (int i = 0; i < n; ++i) { q.steps.push_back ({ f.hz[(size_t) i], f.at[(size_t) i], f.rung[(size_t) i] }); q.lit[(size_t) i] = f.lit[(size_t) i]; }
    }
    for (size_t i = 0; i < stairs.size() && i < was.size(); ++i) for (size_t k = 0; k < 16; ++k) stairs[i].lit[k] = jmax (stairs[i].lit[k], was[i].lit[k] * 0.86f);
    // The view fits what is there, and glides to it.
    wait = s.wait; step = 2 * s.pulse; quicker = s.change == spangle::faster; repaint(); if (drawing) return;                         // it holds still under the hand
    double lo = 1e9, hi = 1, end = 1.4; for (auto& q : stairs) for (auto& k : q.steps) { lo = jmin (lo, k.hz); hi = jmax (hi, k.hz); end = jmax (end, s.wait + q.start + k.at + 3 * s.pulse); } if (lo > hi) return;
    const double middle = std::log2 (lo * hi) / 2, half = jmax (0.6, std::log2 (hi / lo) * 0.56), k = settled ? 0.22 : 1; settled = true; bottom *= std::pow (std::exp2 (middle - half) / bottom, k); ceiling *= std::pow (std::exp2 (middle + half) / ceiling, k); seconds += k * (end - seconds);
}
void Screen::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); const float w = r.getWidth(), h = r.getHeight(); Path edge; edge.addRoundedRectangle (r, 12); g.reduceClipRegion (edge); g.setGradientFill (ColourGradient (Colour (0xff101a26), w / 2, h / 2, glass, 0, 0, true)); g.fillRect (r);
    g.setFont (art::face (9)); for (int n = 0; n < 128; ++n) { const float y = heightOf (hertz (n)); if (y < 4 || y > h - 4) continue; const bool c = n % 12 == 0; g.setColour (glow.withAlpha (c ? 0.20f : 0.045f)); g.fillRect (30.0f, y, w - 30, 0.8f); if (c) { g.setColour (glow.withAlpha (0.65f)); g.drawText (MidiMessage::getMidiNoteName (n, true, true, 3), Rectangle<float> (7, y - 7, 24, 14), Justification::centredLeft); } }
    const double each = seconds > 12 ? 2 : seconds > 5 ? 1 : seconds > 2.4 ? 0.5 : 0.25; g.setColour (glow.withAlpha (0.055f)); for (double t = 0; t < seconds * 1.1; t += each) g.fillRect (across (t), 0.0f, 0.8f, h);
    for (size_t n = 0; n < stairs.size(); ++n)
    {
        const auto& q = stairs[n];
        for (size_t i = 0; i < q.steps.size() && i < 16; ++i)
        {
            const float v = std::sqrt (jlimit (0.0f, 1.0f, q.lit[i])), wide = tread (n, i).getWidth(), x = tread (n, i).getX(), y = heightOf (q.steps[i].hz), dim = q.thrown ? 0.42f : 0.26f;
            g.setGradientFill (ColourGradient (glow.withAlpha (0.10f + 0.42f * v), 0, y, glow.withAlpha (0.015f + 0.06f * v), 0, h, false)); g.fillRect (x, y, wide, h - y);
            if (v > 0.03f) { g.setGradientFill (ColourGradient (glow.withAlpha (0.55f * v), x + wide / 2, y, glow.withAlpha (0.0f), x + wide / 2 + 13 + wide * 0.6f, y, true)); g.fillEllipse (Rectangle<float> (wide * 1.2f + 26, wide * 1.2f + 26).withCentre ({ x + wide / 2, y })); }
            const bool hand = q.mine && q.steps[i].rung == (drawing ? inHand : over); g.setColour (hand ? Colour (0xffffb050) : glow.interpolatedWith (Colours::white, v).withAlpha (dim + (1 - dim) * v)); g.fillRoundedRectangle (x, y - 1.5f, wide, 3.2f, 1.2f);
        }
    }
    if (drawing && inHand >= 0) { const double up = p.value (("step" + String (inHand + 1)).toRawUTF8()), key = p.lastKey + 12 * p.value ("octave") + p.value ("tune") + up; const int n = roundToInt (key), cents = roundToInt (100 * (key - n)); g.setFont (art::face (12)); g.setColour (Colour (0xffffb050)); g.drawText ("Step " + String (inHand + 1) + ": " + (isPositiveAndBelow (n, 128) ? MidiMessage::getMidiNoteName (n, true, true, 3) : String ("beyond")) + (cents == 0 ? String() : (cents > 0 ? " +" : " ") + String (cents) + " cents"), r.reduced (14, 8).removeFromTop (18), Justification::centredRight); }
    Path shine; shine.startNewSubPath (0, 0); shine.lineTo (w * 0.46f, 0); shine.quadraticTo (w * 0.24f, h * 0.28f, 0, h * 0.62f); shine.closeSubPath(); g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.055f), 0, 0, Colours::white.withAlpha (0.0f), h * 0.17f, h * 0.42f, false)); g.fillPath (shine);
}
Rectangle<float> Screen::tread (size_t n, size_t i) const { const float wide = jmax (2.5f, (across (step * (quicker ? std::pow (0.63, (double) n) : 1)) - across (0)) - 1.5f); return { across (wait + stairs[n].start + stairs[n].steps[i].at) - wide / 2, heightOf (stairs[n].steps[i].hz) - 1.5f, wide, 3.2f }; }
int Screen::rungAt (Point<float> at, int hand) const
{
    int best = -1; float least = 1e9f; for (size_t n = 0; n < stairs.size(); ++n) if (stairs[n].mine) for (size_t i = 0; i < stairs[n].steps.size(); ++i) { const auto t = tread (n, i); if (at.x < t.getX() - 1 || at.x > t.getRight() + 1) continue; if (stairs[n].steps[i].rung == hand) return hand; if (const float d = std::abs (t.getCentreY() - at.y); d < least) { least = d; best = stairs[n].steps[i].rung; } } return best;
}
void Screen::move (Point<float> at, bool whole)
{
    inHand = rungAt (at, inHand); if (inHand < 0) return; p.adopt(); auto& q = p.stepOf (inHand); if (! touched[(size_t) inHand]) { touched[(size_t) inHand] = true; q.beginChangeGesture(); }
    const double hz = bottom * std::pow (ceiling / bottom, ((double) getHeight() - 14 - at.y) / (getHeight() - 28)), up = 12 * std::log2 (hz / hertz (p.lastKey + 12 * p.value ("octave") + p.value ("tune"))); q.setValueNotifyingHost (q.convertTo0to1 ((float) jlimit (-24.0, 60.0, whole ? std::round (up) : up)));
}
void Screen::mouseMove (const MouseEvent& e) { over = rungAt (e.position, -1); }
void Screen::mouseDown (const MouseEvent& e) { from = e.position; drawing = false; inHand = -1; over = rungAt (from, -1); }
void Screen::mouseDrag (const MouseEvent& e)
{
    if (! drawing) { if (e.position.getDistanceFrom (from) < 4) return; drawing = true; inHand = rungAt (from, -1); }
    // Every step on the way is moved, however quick the hand.
    const int n = jmax (1, (int) (std::abs (e.position.x - from.x) / 2)); for (int i = 1; i <= n; ++i) move (from + (e.position - from) * ((float) i / (float) n), e.mods.isShiftDown()); from = e.position; look();
}
void Screen::mouseUp (const MouseEvent&) { for (int i = 0; i < spangle::drawnSteps; ++i) if (touched[(size_t) i]) p.stepOf (i).endChangeGesture(); touched = {}; drawing = false; over = inHand >= 0 ? inHand : over; inHand = -1; }

// The strip of pitches.
Pitches::Pitches (SpangleProcessor& q, Screen& s) : p (q), screen (s) { setTitle ("Pitches"); setTooltip ("The whole range of pitch. Press anywhere on it to choose where the clusters start; the red button plays them. The brighter part is what the screen shows"); setMouseCursor (MouseCursor::PointingHandCursor); }
void Pitches::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); const float w = r.getWidth(); Path edge; edge.addRoundedRectangle (r, 6); g.reduceClipRegion (edge); g.setColour (glass); g.fillRect (r); { const float a = heightOf (screen.high()), b = heightOf (screen.low()); g.setColour (glow.withAlpha (0.13f)); g.fillRect (0.0f, a, w, b - a); }
    g.setFont (art::face (8.5f)); for (int n = 36; n < 127; n += 12) { const float y = heightOf (hertz (n)); g.setColour (glow.withAlpha (0.25f)); g.fillRect (0.0f, y, 9.0f, 0.8f); g.setColour (glow.withAlpha (0.65f)); g.drawText (MidiMessage::getMidiNoteName (n, true, true, 3), Rectangle<float> (12, y - 7, w - 12, 14), Justification::centredLeft); }
    const float key = heightOf (hertz (p.lastKey + 12 * p.value ("octave") + p.value ("tune"))); Path mark; mark.addTriangle (w, key - 4, w, key + 4, w - 7, key); g.setColour (Colour (0xffe8553a)); g.fillPath (mark);
    for (auto& d : p.now) if (d.loud > 0.01f) { const float v = std::sqrt (jlimit (0.0f, 1.0f, d.loud.load())), y = heightOf (d.hz); g.setColour (glow.withAlpha (0.25f * v)); g.fillEllipse (-6, y - 5, w * 0.7f, 10); g.setColour (glow.interpolatedWith (Colours::white, v).withAlpha (v)); g.fillRect (0.0f, y - 0.8f, w * 0.45f, 1.6f); }
}
void Pitches::mouseDrag (const MouseEvent& e) { p.lastKey = jlimit (0, 127, keyAt (e.position.y) - 12 * (int) p.value ("octave")); }

// The big red button.
void Thrower::buttonStateChanged() { if (isDown() && held < 0) { held = p.lastKey; p.keys.noteOn (1, held, 0.8f); } else if (! isDown() && held >= 0) { p.keys.noteOff (1, held, 0); held = -1; } }
void Thrower::paintButton (Graphics& g, bool over, bool down)
{
    if (down) { g.setImageResamplingQuality (Graphics::mediumResamplingQuality); pushed.draw (g, 1); } const auto c = getLocalBounds().toFloat().getCentre(); if (down) { g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.10f), c, Colours::black.withAlpha (0.52f), c.translated (42, 0), true)); g.fillEllipse (Rectangle<float> (82, 82).withCentre (c)); } if (over && ! down) { g.setColour (Colours::white.withAlpha (0.07f)); g.fillEllipse (Rectangle<float> (80, 80).withCentre (c)); } if (hasKeyboardFocus (true)) { g.setColour (art::gilt); g.drawEllipse (Rectangle<float> (104, 104).withCentre (c), 1.5f); }
}

// The cards.
Card::Card (SpangleProcessor& p, int i) : processor (p), index (i) { setMouseCursor (MouseCursor::PointingHandCursor); setRepaintsOnMouseActivity (true); refresh(); }
void Card::refresh() { setTitle ("Store " + String (index + 1) + ": " + processor.describe (index)); setTooltip (processor.kept (index) ? processor.describe (index) + ". Click to bring it back; then Play again plays your last phrase with it. Right-click to replace or clear it" : "Empty. Click to keep the present sound here"); repaint(); }
void Card::choose (int what) { if (what == 1) processor.keep (index); else if (what == 2) processor.clear (index); else if (what == 3) processor.recall (index); }
void Card::mouseDown (const MouseEvent& e)
{
    if (! e.mods.isPopupMenu()) return; PopupMenu m; const bool full = processor.kept (index); m.addItem (3, "Use", full); m.addItem (1, full ? "Replace with the present sound" : "Keep the present sound here"); m.addItem (2, "Clear", full);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe = SafePointer<Card> (this)] (int r) { if (safe != nullptr) safe->choose (r); });
}
void Card::mouseUp (const MouseEvent& e) { if (! e.mods.isPopupMenu() && getLocalBounds().contains (e.getPosition())) choose (processor.kept (index) ? 3 : 1); }
void Card::paint (Graphics& g)
{
    // Laid down by hand: never quite straight.
    const float turned[] = { -0.7f, 0.8f, -0.3f, 0.6f, -0.9f, 0.3f, 0.9f, -0.5f }; const auto r = getLocalBounds().toFloat().reduced (3, 2.5f); g.addTransform (AffineTransform::rotation (degreesToRadians (turned[index]), r.getCentreX(), r.getCentreY()));
    for (int k = 3; k > 0; --k) { g.setColour (Colours::black.withAlpha (0.16f)); g.fillRoundedRectangle (r.translated (0.6f * (float) k, 0.8f * (float) k), 1.5f); }
    const bool full = processor.kept (index); g.setColour (isMouseOver() ? Colour (0xfffbf2d8) : Colour (0xffe6dcc2)); g.fillRect (r); g.setColour (Colour (0x507896aa)); for (int k = 0; k < 3; ++k) g.fillRect (r.getX(), r.getY() + 26 + 13 * (float) k, r.getWidth(), 0.7f);
    g.setFont (art::face (12, true)); g.setColour (full ? art::red : art::ink.withAlpha (0.5f)); g.drawText (String (index + 1), r.reduced (5, 3).removeFromTop (15), Justification::left); if (! full) return;
    // The stair in small, as many times as it is thrown.
    const auto n = [&] (const char* id) { return roundToInt (processor.stored (index, id)); }; const bool on = n ("goon") > 0; g.setFont (art::face (10)); g.setColour (art::pencil); if (on || n ("throws") > 1) g.drawText (on ? String ("held") : String::fromUTF8 ("\xc3\x97") + String (n ("throws")), r.reduced (5, 3).removeFromTop (15), Justification::right);
    spangle::Settings s; s.drawn.from = n ("drawnfrom"); for (int k = 0; k < spangle::drawnSteps; ++k) s.drawn.semitones[(size_t) k] = processor.stored (index, ("step" + String (k + 1)).toRawUTF8()); s.length = std::exp2 ((processor.stored (index, "length") - 5) / 2.5); s.ladder = n ("ladder"); s.way = n ("way"); spangle::Random chance; std::vector<spangle::Step> steps; spangle::cluster (1, s.ladder, 0, s, chance, &steps); double lo = 1e9, hi = 0; for (auto& k : steps) { lo = jmin (lo, k.hz); hi = jmax (hi, k.hz); }
    const auto box = Rectangle<float> (r.getX() + 9, r.getY() + 20, r.getWidth() - 18, 28); const float wide = box.getWidth() / (float) jmax (1, (int) steps.size()); for (size_t k = 0; k < steps.size(); ++k) { const float y = box.getBottom() - 3 - (box.getHeight() - 5) * (float) (std::log2 (steps[k].hz / lo) / jmax (0.01, std::log2 (hi / lo))); g.setColour (Colour (0x302b5f86)); g.fillRect (box.getX() + wide * (float) k, y, wide - 0.8f, box.getBottom() - y); g.setColour (Colour (0xff2b5f86)); g.fillRect (box.getX() + wide * (float) k, y, wide - 0.8f, 1.8f); }
    g.setFont (art::face (8.5f, false, true)); g.setColour (art::pencil); g.drawFittedText (SpangleProcessor::ladderName (s.ladder), r.reduced (3, 2).removeFromBottom (13).toNearestInt(), Justification::centred, 1, 0.7f);
}

void Handle::paint (Graphics& g)
{
    // A luggage label.
    g.addTransform (AffineTransform::rotation (-0.008f, (float) getWidth() / 2, (float) getHeight() / 2)); const auto r = getLocalBounds().toFloat().reduced (2, 2.5f); Path p; p.startNewSubPath (r.getX() + 11, r.getY()); p.lineTo (r.getTopRight()); p.lineTo (r.getBottomRight()); p.lineTo (r.getX() + 11, r.getBottom()); p.lineTo (r.getX(), r.getBottom() - 8); p.lineTo (r.getX(), r.getY() + 8); p.closeSubPath();
    for (int k = 3; k > 0; --k) { g.setColour (Colours::black.withAlpha (0.16f)); g.fillPath (p, AffineTransform::translation (0.6f * (float) k, 0.7f * (float) k)); } g.setColour (Colour (isMouseOver() ? 0xffdcb87c : 0xffceaa70)); g.fillPath (p);
    const Point<float> eye (r.getX() + 13, r.getCentreY()); g.setColour (art::red); g.fillEllipse (Rectangle<float> (10, 10).withCentre (eye)); g.setColour (Colour (0xff1e140e)); g.fillEllipse (Rectangle<float> (4, 4).withCentre (eye)); g.setColour (art::ink); g.setFont (art::face (12.5f)); g.drawText ("Drag as WAV", r, Justification::centred);
}
void Handle::mouseDrag (const MouseEvent& e)
{
    if (! isEnabled() || dragging || e.getDistanceFromDragStart() < 6 || make == nullptr) return;
    dragging = true; if (const auto f = make(); f.existsAsFile()) DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}

File SpangleEditor::manualFor (const File& program)
{
    const String name ("The Spangulator Manual.pdf"); for (auto& f : { program.getSiblingFile (name), program.getParentDirectory().getSiblingFile ("Resources").getChildFile (name) }) if (f.existsAsFile()) return f;
    return {};
}
void SpangleEditor::openManual()
{
    const auto f = manualFor (File::getSpecialLocation (File::currentExecutableFile));
    if (f == File() || ! f.startAsProcess()) AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "The Spangulator", "The manual could not be opened. It is \"The Spangulator Manual.pdf\", which came with the plugin.");
}
File SpangleEditor::inDocuments() const { return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("The Spangulator").getNonexistentChildFile ("Phrase " + Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S"), ".wav"); }
void SpangleEditor::save()
{
    chooser = std::make_unique<FileChooser> ("Save the last phrase", inDocuments(), "*.wav");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting, [this] (const FileChooser& c) { const auto f = c.getResult(); if (f != File() && ! p.writeWav (f.withFileExtension ("wav"))) AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "The Spangulator", "That file could not be written."); });
}

void Tag::paintButton (Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat().reduced (1); g.setColour (paper ? Colour (over ? 0xffd9c9a0 : 0xffe6dcc2) : Colours::black.withAlpha (over ? 0.2f : 0.45f)); g.fillRoundedRectangle (r, 4); g.setColour (paper ? art::red : art::gilt.withAlpha (over ? 1.0f : 0.75f)); g.drawRoundedRectangle (r, 4, hasKeyboardFocus (true) ? 2.0f : 1.0f);
    g.setFont (art::face (12)); const auto t = r.translated (0, down ? 1.0f : 0.0f); if (paper) { g.setColour (art::ink); g.drawText (getButtonText(), t, Justification::centred); } else art::gold (g, getButtonText(), t, Justification::centred);
}

struct Source { const char* title; const char* gave; const char* page; };
static const Source sources[] = {
    { "Mark Ayres: A History of the Doctor Who Theme", "How the 1967 version was made. He did cataloguing work at the Workshop. A copy kept by the Internet Archive", "https://web.archive.org/web/20091220092529/http://markayres.rwsprojects.co.uk/DWTheme.htm" },
    { "WikiDelia: Doctor Who", "The theme's versions, and her own words about them", "https://wikidelia.net/wiki/Doctor_Who" } };
About::About() { setTitle ("About The Spangulator"); setDescription ("In tribute to Delia Derbyshire, who laid the electronic spangles over the Doctor Who theme in 1967."); setWantsKeyboardFocus (true); setFocusContainerType (FocusContainerType::keyboardFocusContainer); for (auto& x : sources) addAndMakeVisible (links.add (new Link (x.title, x.page))); addAndMakeVisible (done); done.onClick = [this] { close(); }; }
void About::show() { setVisible (true); toFront (false); if (isShowing()) done.grabKeyboardFocus(); }
bool About::keyPressed (const KeyPress& k) { if (k == KeyPress::escapeKey) close(); return true; }
void About::resized() { const auto r = card(); for (int i = 0; i < links.size(); ++i) links[i]->setBounds (roundToInt (r.getX() + 54), roundToInt (source (i)), 552, 20); done.setBounds (r.toNearestInt().removeFromBottom (72).withSizeKeepingCentre (96, 28)); }
void About::paint (Graphics& g)
{
    g.fillAll (Colours::black.withAlpha (0.62f)); auto r = card(); for (int k = 6; k > 0; --k) { g.setColour (Colours::black.withAlpha (0.1f)); g.fillRoundedRectangle (r.translated (0, 1.5f * (float) k).expanded ((float) k), 5); }
    g.setColour (Colour (0xfff6ecd2)); g.fillRoundedRectangle (r, 3); g.setColour (art::red); g.drawRect (r.reduced (10), 1.5f); g.drawRect (r.reduced (14), 0.6f);
    const auto line = [&] (const String& t, float y, float high, Font f, Colour c, Justification j = Justification::topLeft) { g.setFont (f); g.setColour (c); g.drawFittedText (t, Rectangle<float> (r.getX() + 56, y, r.getWidth() - 112, high).toNearestInt(), j, 5, 1.0f); };
    line ("The Spangulator", r.getY() + 34, 34, art::face (24, true), art::ink); line ("Version " JucePlugin_VersionString, r.getY() + 68, 18, art::face (11), art::pencil);
    line ("In tribute to Delia Derbyshire of the BBC Radiophonic Workshop, who in 1967 laid rising patterns of tones over the Doctor Who theme. They became known as electronic spangles.", r.getY() + 98, 66, art::face (14, false, true), art::ink);
    line ("She had made the theme itself in 1963, with Dick Mills, from a tune by Ron Grainer. This instrument throws clusters of its own, every one of them made by code, and does not play the tune.", r.getY() + 172, 40, art::face (12), art::ink); line ("Where this was learned", r.getY() + 232, 20, art::face (13, true), art::red);
    for (int i = 0; i < links.size(); ++i) line (String (sources[i].gave) + ".", source (i) + 20, 18, art::face (11), art::pencil);
    line (String::fromUTF8 ("Copyright \xc2\xa9 2026 Stephen Hobley.\nFree software, with no warranty, under the GNU Affero General Public License, version 3.\nAn independent tribute, not made or endorsed by the BBC."), r.getBottom() - 101, 44, art::face (10.5f), art::pencil, Justification::centred);
}

// The controls.
void SpangleEditor::common (Component& c, SettableTooltipClient& t, const char* id, const char* tip) { c.setTitle (p.state.getParameter (id)->getName (64)); t.setTooltip (tip); content.addAndMakeVisible (c); }
void SpangleEditor::knob (int x, int y, const char* id, const char* text, const char* tip)
{
    Control c; auto* q = p.state.getParameter (id); auto s = std::make_unique<Slider> (Slider::RotaryHorizontalVerticalDrag, Slider::TextBoxBelow); s->setTextBoxStyle (Slider::TextBoxBelow, false, 66, 15); s->setColour (Slider::textBoxTextColourId, Colour (0xff15171a)); s->setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack); s->setBounds (x - 33, y + 34, 66, 73); common (*s, *s, id, tip); c.slider = std::make_unique<State::SliderAttachment> (p.state, id, *s);
    if (const auto unit = q->getLabel(); unit == "c/s" || unit == "ms" || unit == "dB" || unit == "s") s->setTextValueSuffix (" " + unit); s->setDoubleClickReturnValue (true, q->convertFrom0to1 (q->getDefaultValue())); c.label = text; c.part = std::move (s); add (std::move (c), id);
}
void SpangleEditor::lever (int x, int y, int w, const char* id, const char* text, const char* tip) { Control c; auto b = std::make_unique<ToggleButton> (text); b->setBounds (x - 9, y - 6, w + 9, 46); common (*b, *b, id, tip); c.button = std::make_unique<State::ButtonAttachment> (p.state, id, *b); c.part = std::move (b); add (std::move (c), id); }
void SpangleEditor::choice (int x, int y, int w, const char* id, const char* text, const char* tip) { Control c; auto b = std::make_unique<ComboBox>(); b->addItemList (dynamic_cast<AudioParameterChoice*> (p.state.getParameter (id))->choices, 1); b->setBounds (x, y, w, 24); common (*b, *b, id, tip); c.box = std::make_unique<State::ComboBoxAttachment> (p.state, id, *b); c.label = text; c.part = std::move (b); add (std::move (c), id); }

SpangleEditor::SpangleEditor (SpangleProcessor& q) : AudioProcessorEditor (q), screen (q), pitches (q, screen), thrower (q), p (q)
{
    setLookAndFeel (&style); addAndMakeVisible (content); content.setInterceptsMouseClicks (false, true); content.addAndMakeVisible (screen); screen.setBounds (134, 70, 746, 226); content.addAndMakeVisible (pitches); pitches.setBounds (72, 70, 46, 226); content.addAndMakeVisible (thrower); thrower.setBounds (910, 118, 116, 116); thrower.setTooltip ("Throws the last key again. Hold it down as you would a key");
    presets.getProperties().set ("framed", true); { int i = 0; for (auto& s : p.presets()) presets.addItem (s.name, ++i); } presets.setTextWhenNothingSelected ("Choose a sound"); presets.setTitle ("Presets"); content.addAndMakeVisible (presets); presets.setBounds (212, 9, 250, 24); presets.onChange = [this] { p.usePreset (presets.getSelectedItemIndex()); };
    struct K { int x; const char *id, *name, *help; }; const auto row = [this] (int y, std::initializer_list<K> l) { for (auto& k : l) knob (k.x, y, k.id, k.name, k.help); };

    int y = 406; groups.push_back ({ "The cluster", { 14, y, 720, 118 } }); choice (28, y + 32, 176, "ladder", "", "The pitches it climbs. The measured ones keep the uneven steps and timing of the example. Draw on the screen to make your own"); choice (28, y + 80, 176, "way", "Direction", "Up, down, up by every other step and back by the rest, or in no order");
    row (y, { { 242, "speed", "Speed", "How many pulses a second. A new step comes on about every second pulse" }, { 315, "length", "Length", "How many steps. In the middle is each ladder's usual number" }, { 388, "slide", "Slide", "How far the higher tones slide upwards as they sound. Past the middle, all of them swoop" }, { 461, "scatter", "Scatter", "How loosely it is thrown: in time, pitch and loudness" }, { 534, "linger", "Linger", "How long each step goes on repeating after its peak" }, { 607, "valve", "Valve", "Brighter and rougher, like an oscillator driven too hard. At 0 the tones are pure" }, { 680, "metal", "Metal", "A ring modulator on each tone, for a clang. At 0 it is off" } });
    groups.push_back ({ "The key", { 742, y, 344, 118 } });
    row (y, { { 780, "octave", "Octave", "Moves the clusters up or down against the key" }, { 847, "tune", "Tune", "And in semitones" }, { 914, "under", "Note beneath", "A plain note at the key's own pitch, for as long as it is held" }, { 981, "wait", "Wait", "How long after the key the first cluster is thrown, in seconds" }, { 1048, "output", "Output", "Loudness" } });

    y = 532; groups.push_back ({ "Throws", { 14, y, 420, 118 } }); lever (28, y + 50, 100, "goon", "While held", "Goes on throwing for as long as the key is down"); choice (144, y + 32, 132, "change", "Each throw", "What is different from one throw to the next"); choice (144, y + 80, 132, "everysync", "Step", "The time between throws: in time with the song, or free");
    row (y, { { 324, "throws", "Throws", "How many clusters one key throws" }, { 394, "every", "Every", "When it is free: the seconds from one throw to the next" } });
    groups.push_back ({ "Tape echo", { 442, y, 398, 118 } }); lever (456, y + 24, 62, "echo", "On", "Repeats off tape"); choice (458, y + 80, 104, "echosync", "Step", "In time with the song, or free");
    row (y, { { 602, "echotime", "Time", "When it is free: the time between repeats" }, { 668, "again", "Repeats", "How much goes round again" }, { 734, "echomuch", "Amount", "How loud the repeats are" }, { 800, "drive", "Drive", "How far the tape is recorded too loud" } });
    groups.push_back ({ "Plate", { 848, y, 238, 118 } }); lever (862, y + 50, 62, "plate", "On", "A big metal plate, for reverberation"); row (y, { { 968, "platetime", "Length", "How long it lasts" }, { 1042, "platemuch", "Amount", "How loud it is" } });

    for (int i = 0; i < SpangleProcessor::stores; ++i) { auto* c = cards.add (new Card (p, i)); content.addAndMakeVisible (c); c->setBounds (18 + 85 * i, 326, 82, 72); }
    content.addAndMakeVisible (again); again.setBounds (706, 330, 116, 28); again.setTooltip ("Plays your last phrase again with the sound as it is now. Press again to stop"); again.onClick = [this] { p.playAgain(); };
    content.addAndMakeVisible (keeper); keeper.setBounds (706, 366, 116, 28); keeper.setTooltip ("Puts everything you have set on the first empty card. It is saved with the song"); keeper.onClick = [this] { for (int i = 0; i < SpangleProcessor::stores; ++i) if (! p.kept (i)) { p.keep (i); break; } };
    content.addAndMakeVisible (handle); handle.setBounds (834, 327, 244, 34); handle.setMouseCursor (MouseCursor::DraggingHandCursor); handle.setRepaintsOnMouseActivity (true); handle.setTooltip ("Drag from here to a track or a folder: the last phrase you played, with the sound as it is now, until every throw is over. A phrase ends when no key has been down for two seconds. The file is kept in Documents, The Spangulator"); handle.make = [this] { const auto f = inDocuments(); return p.writeWav (f) ? f : File(); };
    content.addAndMakeVisible (saver); saver.setBounds (836, 366, 240, 28); saver.setTooltip ("Saves the last phrase you played where you choose"); saver.onClick = [this] { save(); };
    content.addAndMakeVisible (help); help.setBounds (822, 9, 48, 25); help.setTooltip ("Opens the manual, a PDF"); help.onClick = [this] { openManual(); };
    content.addAndMakeVisible (about); about.setBounds (876, 9, 52, 25); about.setTooltip ("What this is"); about.onClick = [this] { card.show(); }; content.addChildComponent (card); card.setBounds (0, 0, width, height);
    setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) width / height); setResizeLimits (width * 2 / 3, height * 2 / 3, width * 2, height * 2); setSize (width, height); timerCallback(); startTimerHz (40);
}
void SpangleEditor::timerCallback()
{
    if (const int n = p.changes; n != seen) { seen = n; bool space = false; for (auto* c : cards) c->refresh(); for (int i = 0; i < SpangleProcessor::stores; ++i) space |= ! p.kept (i); keeper.setEnabled (space); }
    const bool any = p.recorder.any(); again.setEnabled (any); saver.setEnabled (any); handle.setEnabled (any); handle.setAlpha (any ? 1.0f : 0.55f); again.setButtonText (p.replaying ? "Stop" : "Play again"); screen.look(); pitches.repaint();
    const float dB = Decibels::gainToDecibels (p.level.load(), -50.0f); const int now = roundToInt (116 * jlimit (0.0f, 1.0f, (dB + 50) / 50)), lit = jmin (10, screen.alight()); const auto say = any ? "Key: " + MidiMessage::getMidiNoteName (p.lastKey, true, true, 3) : String (reminder);
    if (now != bar || say != said) { bar = now; said = say; repaint (0, 0, getWidth(), getHeight() * 44 / height); } if (lit != lamp) { lamp = lit; const float k = (float) getWidth() / width; repaint (Rectangle<float> (940 * k, 72 * k, 56 * k, 46 * k).toNearestInt()); }
}
void SpangleEditor::paint (Graphics& g)
{
    g.addTransform (AffineTransform::scale ((float) getWidth() / width)); g.setImageResamplingQuality (Graphics::mediumResamplingQuality); backdrop.draw (g, 0);
    if (lamp > 0) { const float v = 0.35f + 0.065f * (float) lamp; g.setGradientFill (ColourGradient (Colour (0xffffb050).withAlpha (0.75f * v), 968, 95, Colour (0x00ff8a30), 990, 95, true)); g.fillEllipse (946, 73, 44, 44); g.setColour (Colour (0xfffff0c8).withAlpha (0.8f * v)); g.fillEllipse (964, 91, 8, 8); }
    g.setFont (art::face (18.5f, true)); art::gold (g, "The Spangulator", { 30, 6, 180, 30 }, Justification::centredLeft); g.setFont (art::face (12, false, true)); art::gold (g, said, { 482, 7, 332, 28 }, Justification::centredLeft); g.setColour (bar > 108 ? Colour (0xffe04a30) : Colour (0xffe2a03c)); if (bar > 0) g.fillRoundedRectangle (942.0f, 19.0f, (float) bar, 5.0f, 2);
    g.setFont (art::face (12.5f, true)); for (auto& x : groups) art::engraved (g, x.title, x.area.toFloat().withTrimmedLeft (22).withTrimmedTop (4).withHeight (18), Justification::centredLeft);
    g.setFont (art::face (11)); for (auto& c : controls) if (c.label.isNotEmpty()) { const auto r = c.part->getBounds().toFloat(); art::engraved (g, c.label, { r.getX() - (c.slider ? 6.0f : -2.0f), r.getY() - (c.slider ? 14.0f : 17.0f), r.getWidth() + 12, 15 }, c.slider ? Justification::centred : Justification::centredLeft); }
}
void SpangleEditor::resized() { content.setBounds (0, 0, width, height); content.setTransform (AffineTransform::scale ((float) getWidth() / width)); }
