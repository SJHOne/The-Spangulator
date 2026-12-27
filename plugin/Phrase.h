#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <bitset>

/** What was played: keys, breath and bend, in seconds from the first key. */
struct Phrase
{
    enum Kind { on, off, breath, bend }; struct Event { double at = 0; Kind kind = on; int note = 0; float value = 0; };
    std::vector<Event> events; double seconds = 0; bool empty() const { return events.empty(); }
};

/** Keeps the last phrase. One starts with the first key after a pause and goes on until there has been no key down for two seconds. The audio thread writes, and never waits;
    the window's thread copies. Phrases go into two stores by turns, so that a copy is only spoilt if two more begin while it is made, and then it is made again. */
class Recorder
{
public:
    static constexpr double pause = 2, longest = 180; static constexpr int room = 32768;
    Recorder() { for (auto& b : banks) b.events.resize (room); }
    void key (bool down, int note, float velocity, double t, float breath, float bend)
    {
        if (down) { if (now < 0 || (held.none() && t - lastOff > pause)) begin (t, breath, bend); held.set ((size_t) note); add ({ t - start, Phrase::on, note, velocity }, false); }
        else if (held.test ((size_t) note)) { held.reset ((size_t) note); lastOff = t; add ({ t - start, Phrase::off, note, 0 }, true); if (held.none()) banks[now].end = t - start; }
        if (now >= 0) banks[now].down = held.any();
    }
    void control (Phrase::Kind k, float v, double t) { if (now >= 0 && (held.any() || t - lastOff <= pause)) add ({ t - start, k, 0, v }, false); }
    void allOff (double t) { for (int n = 0; n < 128; ++n) if (held.test ((size_t) n)) key (false, n, 0, t, 0, 0); }
    void time (double t) { if (now >= 0) banks[now].clock = juce::jmin (longest, t - start); }
    bool any() const { return begun.load() > 0; } int phrases() const { return begun; }
    Phrase copy() const
    {
        for (int tries = 0; tries < 20; ++tries)
        {
            const int g = begun.load (std::memory_order_acquire); if (g == 0) return {}; const auto& b = banks[(g - 1) & 1]; Phrase p; const int n = b.count.load (std::memory_order_acquire); p.events.assign (b.events.begin(), b.events.begin() + n); p.seconds = b.down ? b.clock.load() : b.end.load();
            if (begun.load (std::memory_order_acquire) - g < 1) { p.events.erase (std::remove_if (p.events.begin(), p.events.end(), [&] (const Phrase::Event& e) { return e.at > p.seconds; }), p.events.end()); return p; }
        }
        return {};
    }
private:
    struct Bank { std::vector<Phrase::Event> events; std::atomic<int> count { 0 }; std::atomic<double> end { 0 }, clock { 0 }; std::atomic<bool> down { false }; };
    void begin (double t, float breath, float bend) { const int g = begun.load(); now = g & 1; auto& b = banks[now]; b.count = 0; b.end = 0; b.clock = 0; b.down = true; start = t; add ({ 0, Phrase::breath, 0, breath }, false); add ({ 0, Phrase::bend, 0, bend }, false); begun.store (g + 1, std::memory_order_release); }
    /** Keys are always let go, even when it is full. */
    void add (Phrase::Event e, bool must) { if (now < 0) return; auto& b = banks[now]; const int n = b.count; if (n >= room - (must ? 0 : 256) || (! must && e.at > longest)) return; b.events[(size_t) n] = e; b.count.store (n + 1, std::memory_order_release); }
    Bank banks[2]; std::atomic<int> begun { 0 }; int now = -1; double start = 0, lastOff = -1e9; std::bitset<128> held;
};
