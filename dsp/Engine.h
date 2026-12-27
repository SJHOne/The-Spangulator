#pragma once
#include <atomic>
#include <cstdint>
#include "Common.h"
#include "Treatment.h"

namespace spangle
{
struct Rung { double ratio, at, dB; };                  // pitch against the lowest, seconds after the first, loudness
/** lowest: the pitch it was measured at, or 0 when it is a scale. usual: how many rungs it has unless told otherwise. */
struct Ladder { const char* name; double lowest; int usual; std::vector<Rung> rungs; };
constexpr double pulseGap = 0.049;                      // as measured; a note comes back on every third pulse
constexpr int measuredLadders = 3;
inline const std::vector<Ladder>& ladders()
{
    static const std::vector<Ladder> all = []
    {
        auto found = [] (const char* name, std::vector<Rung> r) { const double f = r[0].ratio, t = r[0].at; for (auto& k : r) { k.ratio /= f; k.at -= t; } const int n = (int) r.size(); return Ladder { name, f, n, r }; };
        auto even = [] (const char* name, int usual, std::vector<double> ratios) { Ladder l { name, 0, usual, {} }; for (size_t i = 0; i < ratios.size(); ++i) l.rungs.push_back ({ ratios[i], 0, 0 }); return l; };
        auto scale = [&] (const char* name, int usual, std::vector<double> steps) { std::vector<double> r; for (int i = 0; i < 16; ++i) r.push_back (std::exp2 (steps[(size_t) i % steps.size()] / 12 + i / (int) steps.size())); return even (name, usual, r); };
        const std::vector<Rung> two { { 1421, 2.175, -14 }, { 1540, 2.229, -12 }, { 1588, 2.329, -11 }, { 1710, 2.540, -5 }, { 1770, 2.640, -3 }, { 1876, 2.754, -9 }, { 1985, 2.850, -5 }, { 2159, 2.953, -3 }, { 2330, 3.053, -2 }, { 2643, 3.155, 0 }, { 3065, 3.257, 0 }, { 3174, 3.358, -4 } };
        std::vector<double> smooth; for (auto& r : two) smooth.push_back (r.ratio / 1421);
        return std::vector<Ladder> {
            found ("Measured, first", { { 1707, .686, -18 }, { 1763, .788, -19 }, { 1859, .902, -14 }, { 1984, .994, -8 }, { 2155, 1.107, -7 }, { 2307, 1.195, -5 }, { 2655, 1.317, -3 }, { 3063, 1.413, 0 }, { 3165, 1.509, -5 }, { 3240, .780, -15 } }),
            found ("Measured, second", two),
            found ("Measured, third", { { 1421, 3.861, -26 }, { 1534, 4.069, -24 }, { 1585, 4.322, -17 }, { 1701, 4.376, -7 }, { 1766, 4.484, -13 }, { 1919, 4.298, -7 }, { 2015, 4.697, -3 }, { 2157, 4.647, -5 }, { 2266, 4.604, -6 }, { 2670, 4.703, -5 }, { 3180, 4.815, -6 }, { 3065, 5.094, -2 }, { 3600, 4.915, 0 } }),
            scale ("Minor", 10, { 0, 2, 3, 5, 7, 9, 10 }), scale ("Minor seventh", 7, { 0, 3, 7, 10 }), scale ("Whole tone", 8, { 0, 2, 4, 6, 8, 10 }), even ("Measured, evenly timed", 12, smooth),
            scale ("Minor ninth", 7, { 0, 3, 7, 10, 12, 14, 15, 19, 22, 24, 26, 27, 31, 34, 36, 38 }), scale ("Major", 10, { 0, 2, 4, 5, 7, 9, 11 }), scale ("Pentatonic", 9, { 0, 2, 4, 7, 9 }), scale ("Chromatic", 12, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }),
            even ("Harmonics", 9, { 4 / 4., 5 / 4., 6 / 4., 7 / 4., 8 / 4., 9 / 4., 10 / 4., 11 / 4., 12 / 4., 13 / 4., 14 / 4., 15 / 4., 16 / 4., 17 / 4., 18 / 4., 19 / 4. }) };
    }();
    return all;
}
/** The ladder after the last is the one drawn by hand: its pitches, in semitones from the key, with the timing and loudness of the one it was drawn from. */
constexpr int drawnSteps = 16;
inline int drawnLadder() { return (int) ladders().size(); }
struct Drawn { int from = 5; std::array<double, drawnSteps> semitones { 0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30 }; };
/** A ladder's rungs, made up to sixteen: those after its own go on evenly. */
inline Ladder sixteen (int which)
{
    Ladder l = ladders()[(size_t) std::clamp (which, 0, drawnLadder() - 1)]; double last = 0, top = 0; for (auto& r : l.rungs) { last = std::max (last, r.at); top = std::max (top, r.ratio); }
    while (l.rungs.size() < (size_t) drawnSteps) { last += 2 * pulseGap; top *= std::exp2 (1 / 12.0); l.rungs.push_back ({ top, last, -5 }); } return l;
}
enum { up, down, thereAndBack, scattered, ways };
enum { same, faster, anotherWay, nextLadder, changes };

struct Settings
{
    int ladder = 1, way = up; double pulse = pulseGap, length = 1, slide = 1, scatter = 0, linger = 1, tune = 0; int octave = 0;
    int throws = 1, change = same; double every = 1.55; bool goOn = false;
    double under = 0, wait = 0, drive = 0, wobble = 0.2, echo = 0, echoTime = 0.44, again = 0.45, plate = 0.35, plateTime = 1.8, output = 1, bend = 1; Drawn drawn; double valve = 0, metal = 0;
};
struct Pair { double left = 0, right = 0; };
/** One short tone of a cluster. */
struct Pulse { double at = 0, hz = 0, slide = 0, seconds = 0, amp = 0, pan = 0.5, phase = 0; int step = 0, turn = 0; double ring = 0; };
/** For the picture: one step of a cluster, its pitch and when it peaks. */
struct Step { double hz = 0, at = 0; int rung = 0; };

/** Everything one throw will play, in seconds from its start. */
inline std::vector<Pulse> cluster (double hz, int first, int turn, const Settings& s, Random& chance, std::vector<Step>* steps = nullptr)
{
    const bool byHand = first >= drawnLadder(); if (byHand) first = std::clamp (s.drawn.from, 0, drawnLadder() - 1);
    const int total = (int) ladders().size(), which = s.change == nextLadder ? (first + turn) % total : first, way = s.change == anotherWay ? (s.way + turn) % ways : s.way; Ladder mine; if (byHand && which == first) { mine = sixteen (first); for (size_t i = 0; i < mine.rungs.size(); ++i) mine.rungs[i].ratio = std::exp2 (s.drawn.semitones[i] / 12); } const auto& l = byHand && which == first ? mine : ladders()[(size_t) which]; const double root0 = hz, pulse = s.pulse * (s.change == faster ? std::pow (0.63, turn) : 1);
    if (which < measuredLadders && first < measuredLadders) hz *= l.lowest / ladders()[(size_t) first].lowest;             // the three keep their places against one another
    const int n = std::clamp ((int) std::lround (l.usual * s.length), 2, (int) l.rungs.size()); std::vector<int> o; for (int i = 0; i < n; ++i) o.push_back (i);
    if (way == down) std::reverse (o.begin(), o.end()); else if (way == thereAndBack) { std::vector<int> q; for (int i = 0; i < n; i += 2) q.push_back (i); for (int i = n - 1; i >= 0; i -= 2) q.push_back (i); o = q; } else if (way == scattered) for (int i = (int) o.size() - 1; i > 0; --i) std::swap (o[(size_t) i], o[(size_t) (chance.even() * (i + 1))]);
    std::vector<double> r; for (int i : o) r.push_back (l.rungs[(size_t) i].ratio);
    std::vector<Pulse> y; const double lead = 3.9 * pulse; const double root = l.lowest > 0 ? l.lowest / 1421 : 1;
    for (int k = 0; k < (int) r.size(); ++k)
    {
        const bool as = l.lowest > 0; const double at = lead + (as ? l.rungs[(size_t) std::min (k, n - 1)].at * pulse / pulseGap : 2.0 * k * pulse), dB = as ? l.rungs[(size_t) std::min (k, n - 1)].dB : -14 + 14 * std::min (1.0, k / (0.6 * (double) r.size()));
        const double f = hz * r[(size_t) k], high = std::clamp ((r[(size_t) k] * root * 1421 / 3000 - 0.55) / 0.45, 0.0, 1.0); const int after = (int) std::lround ((5 + 3 * high) * std::max (0.4, s.linger));
        if (steps != nullptr) steps->push_back ({ f, at, o[(size_t) k] });
        for (int j = -2; j <= after; ++j)
        {
            const double loud = dB - (j < 0 ? -9.0 * j : 8 * (1 - 0.5 * high) * j / std::max (0.1, s.linger)) + 4 * s.scatter * chance.bell(), t = at + 3 * j * pulse + pulse * s.scatter * 1.2 * chance.bell(), seconds = pulse * 1.6 * (1 + 0.35 * high);
            Pulse p { t - seconds / 2, f * std::exp2 ((0.02 + 0.5 * s.scatter) * chance.bell() / 12), 0.018 * high * s.slide + 0.10 * std::max (0.0, s.slide - 1), seconds, std::pow (10.0, loud / 20), 0.5 + 0.3 * std::sin (2.4 * k), chance.even(), k, 0, 0.618 * root0 }; if (p.at >= 0 && loud > -50) y.push_back (p);
        }
    }
    std::sort (y.begin(), y.end(), [] (const Pulse& a, const Pulse& b) { return a.at < b.at; }); return y;
}

class Engine
{
public:
    static constexpr int most = 6;
    void prepare (double r) { rate = r; ladders(); reset(); }
    void reset() { for (auto& t : thrown) t = {}; for (auto& n : notes) n = {}; pool.clear(); pool.reserve (1024); steps.reserve (32); newest = 0; for (auto& f : flights) f.turn = -1; chance = {}; count = 0; tick = 0; fresh = true; amount = {}; bend = 1; clusters = 0; for (int i = 0; i < 2; ++i) { side[i].tape.prepare (rate); side[i].echo.prepare (rate); side[i].plate.prepare (rate, i ? 1.063 : 1); } }
    void on (double note, double velocity, const Settings& s)
    {
        auto* t = &thrown[0]; for (auto& q : thrown) { if (! q.live) { t = &q; break; } if (q.order < t->order) t = &q; }
        *t = {}; t->live = t->held = true; t->note = (int) note; t->hz = hertz (note + 12 * s.octave + s.tune); t->loud = 0.25 + 0.75 * velocity / 0.8; t->ladder = s.ladder; t->order = ++count; t->clock = -s.wait; newest = t->order; for (auto& f : flights) f.turn = -1;
        if (s.under > 0) { auto* n = &notes[0]; for (auto& q : notes) if (q.level < n->level) n = &q; const double keep = n->level > 1e-3 ? n->phase : 0; *n = {}; n->note = (int) note; n->held = true; n->hz = hertz (note); n->loud = t->loud; n->phase = keep; }
    }
    void off (int note) { for (auto& t : thrown) if (t.note == note) t.held = false; for (auto& n : notes) if (n.note == note) n.held = false; }
    void allOff() { for (auto& t : thrown) t = {}; for (auto& n : notes) n.held = false; for (auto& p : pool) p.loud = 0; }
    Pair next (const Settings& s)
    {
        if (tick == 0) control (s);
        tick = (tick + 1) % 16; Pair y; const bool toned = amount[5] > 1e-5 || amount[6] > 1e-5;
        for (auto& t : thrown) if (t.live) { while (t.at < t.list.size() && t.list[t.at].at <= t.clock) { if (pool.size() < 1024) { pool.push_back ({ t.list[t.at], 0, t.loud, 0, t.order }); if (toned) shade (pool.back()); } ++t.at; } t.clock += 1 / rate; }
        for (size_t i = 0; i < pool.size();)
        {
            auto& q = pool[i]; const auto& p = q.p; const double u = q.age / p.seconds; if (u >= 1) { pool[i] = pool.back(); pool.pop_back(); continue; }
            const double w = toned ? wave (0.5 * u) : std::sin (pi * u), v = 0.30 * p.amp * q.loud * w * std::sqrt (std::sqrt (w)) * (toned ? tone (q) : std::sin (2 * pi * q.phase)); y.left += v * std::sqrt (1 - p.pan); y.right += v * std::sqrt (p.pan);
            q.phase += p.hz * bend * (1 + p.slide * (u - 0.5)) / rate; q.phase -= std::floor (q.phase); q.age += 1 / rate; ++i;
        }
        for (auto& n : notes) if (n.note >= 0) { n.level += (n.held ? rise : fall) * ((n.held ? 1 : 0) - n.level); if (! n.held && n.level < 1e-5) { n = {}; continue; } n.phase += n.hz * bend / rate; n.phase -= std::floor (n.phase); const double a = 2 * pi * n.phase, v = 0.20 * amount[0] * n.loud * n.level * (std::sin (a) + 0.3 * std::sin (2 * a) + 0.12 * std::sin (3 * a)); y.left += v; y.right += v; }
        return { through (side[0], y.left, s), through (side[1], y.right, s) };
    }
    /** For the picture: the tones sounding now. */
    template <class F> void each (F f) const { for (auto& q : pool) f (q.p.hz, q.p.amp * std::sin (pi * std::min (1.0, q.age / q.p.seconds)), q.p.pan); for (auto& n : notes) if (n.note >= 0) f (n.hz, 0.6 * n.level, 0.5); }
    bool busy() const { if (! pool.empty()) return true; for (auto& t : thrown) if (t.live) return true; for (auto& n : notes) if (n.note >= 0) return true; return false; }
    int thrownSoFar() const { return clusters; }
    /** Every key let go, but what has been thrown is played out. */
    void letGo() { for (auto& t : thrown) t.held = false; for (auto& n : notes) n.held = false; }
    /** The clusters of the newest key, for the window to draw: written by the audio thread, a turn at a time, and read by the window's. turn is -1 until it is thrown. */
    struct Flight { std::atomic<int> turn { -1 }, serial { 0 }, count { 0 }; std::atomic<float> start { 0 }; std::array<std::atomic<float>, 16> hz {}, at {}, lit {}; std::array<std::atomic<int>, 16> rung {}; };
    static constexpr int kept = 8; std::array<Flight, kept> flights; std::atomic<int> latest { 0 };
    /** How brightly each of their steps is sounding. Call it once a block. */
    void light()
    {
        std::array<std::array<float, 16>, kept> v {}; for (auto& q : pool) if (q.order == newest) { auto& x = v[(size_t) (q.p.turn % kept)][(size_t) (q.p.step & 15)]; x = std::max (x, (float) (std::min (1.0, q.p.amp * q.loud) * std::sin (pi * std::min (1.0, q.age / q.p.seconds)))); }
        for (size_t i = 0; i < kept; ++i) for (size_t k = 0; k < 16; ++k) flights[i].lit[k] = v[i][k];
    }
private:
    struct Chain { Tape tape; Echo echo; Plate plate; };
    struct Thrown { bool live = false, held = false; int note = -1, ladder = 0, turn = 0; double hz = 0, loud = 1, clock = 0, due = 0; size_t at = 0; std::vector<Pulse> list; uint32_t order = 0; };
    struct Under { int note = -1; bool held = false; double hz = 0, loud = 0, level = 0, phase = 0; };
    struct Sounding { Pulse p; double age, loud, phase = 0; uint32_t order = 0; int many = 0; std::array<double, 8> share {}; };
    /** Valve: harmonics are added, mostly the odd ones, as when an oscillator is driven towards a square wave; none that the sample rate cannot hold. Metal: a ring modulator, with one tone for the whole cluster, which is not in tune with any of its steps. */
    double tone (const Sounding& q) const
    {
        const double y1 = wave (q.phase), m = amount[6]; double y = y1;
        if (amount[5] > 1e-5) { const double c2 = 2 * wave (q.phase + 0.25); double older = 0, old = y1; for (int n = 0; n < q.many; ++n) { const double now = c2 * old - older; older = old; old = now; y += q.share[(size_t) n] * now; } y *= 1 - 0.18 * amount[5]; }
        return m > 1e-5 ? y * (1 - m + m * 1.41 * wave (q.p.ring * bend * q.age)) : y;
    }
    /** How much of each harmonic, from the second. Worked out when a tone begins, and then once in sixteen samples. */
    void shade (Sounding& q) const
    {
        static constexpr double share[] = { .20, .42, .10, .26, .05, .17, .03, .11 }; q.many = 0; for (int n = 0; n < 8; ++n) { const double room = (0.46 * rate - (n + 2) * q.p.hz * bend - (amount[6] > 1e-5 ? q.p.ring * bend : 0)) / (0.05 * rate); if (room <= 0) break; q.share[(size_t) n] = amount[5] * share[n] * std::min (1.0, room); ++q.many; }
    }
    /** A sine from a table, x in turns and not below 0; within a millionth. */
    static double wave (double x)
    {
        static const std::vector<double> table = [] { std::vector<double> t; for (int i = 0; i <= 4096; ++i) t.push_back (std::sin (2 * pi * i / 4096)); return t; }(); x = 4096 * (x - (double) (int64_t) x); const auto i = (size_t) x; const double f = x - (double) i; return table[i] + f * (table[i + 1] - table[i]);
    }
    void show (const Thrown& t)
    {
        auto& f = flights[(size_t) (t.turn % kept)]; f.turn = -1; const int n = std::min (16, (int) steps.size()); for (int i = 0; i < n; ++i) { f.hz[(size_t) i] = (float) steps[(size_t) i].hz; f.at[(size_t) i] = (float) steps[(size_t) i].at; f.rung[(size_t) i] = steps[(size_t) i].rung; }
        f.count = n; f.start = (float) t.due; f.serial = clusters + 1; latest = clusters + 1; f.turn.store (t.turn, std::memory_order_release);
    }
    double through (Chain& k, double y, const Settings& s)
    {
        const double t = k.tape.next (y * 2, s.wobble); y += amount[4] * (0.5 * t * (1 + 1.3 * s.drive) - y); const double e = k.echo.next (y, s.echoTime, s.again), dry = y; y += amount[1] * e; y += amount[2] * 0.16 * k.plate.next (dry + amount[1] * e); y *= amount[3];
        const double m = std::abs (y); return m < 0.7 ? y : std::copysign (0.7 + 0.3 * std::tanh ((m - 0.7) / 0.3), y);
    }
    void control (const Settings& s)
    {
        const double k = fresh ? 1 : towards (0.02, rate / 16), goal[] = { s.under, s.echo, s.plate, s.output, s.drive > 0 ? 1.0 : 0.0, s.valve, s.metal }; fresh = false; for (size_t i = 0; i < amount.size(); ++i) amount[i] += k * (goal[i] - amount[i]); bend += k * (s.bend - bend); rise = towards (0.18, rate); fall = towards (0.25, rate);
        wave (0); if (amount[5] > 1e-5) for (auto& q : pool) shade (q);
        for (auto& q : side) { q.tape.set (0.3 + 2.4 * s.drive, mix (12000, 5200, s.drive)); q.plate.last (s.plateTime); }
        for (auto& t : thrown) if (t.live && t.clock >= t.due)
        {
            const bool more = s.goOn ? t.held || t.turn == 0 : t.turn < s.throws;
            if (more) { steps.clear(); auto fresh_ = cluster (t.hz, t.ladder, t.turn, s, chance, &steps); for (auto& p : fresh_) { p.at += t.due; p.turn = t.turn; } if (t.order == newest) show (t); t.list.erase (t.list.begin(), t.list.begin() + (std::ptrdiff_t) t.at); t.at = 0; t.list.insert (t.list.end(), fresh_.begin(), fresh_.end()); std::sort (t.list.begin(), t.list.end(), [] (const Pulse& a, const Pulse& b) { return a.at < b.at; }); t.due += s.every * (s.change == faster ? std::pow (0.72, t.turn) : 1); ++t.turn; ++clusters; }
            else if (t.at >= t.list.size()) t.live = false;
        }
    }
    std::array<Thrown, most> thrown; std::array<Under, most> notes; std::vector<Sounding> pool; Random chance; Chain side[2]; std::array<double, 7> amount {}; double rate = 48000, bend = 1, rise = 0, fall = 0; int tick = 0, clusters = 0; uint32_t count = 0, newest = 0; std::vector<Step> steps; bool fresh = true;
};
}
