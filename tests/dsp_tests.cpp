// The engine by itself. Usage: dsp_tests
#include "../dsp/Engine.h"
#include <chrono>
#include <cstdio>
#include <memory>
#include <string>
using namespace spangle;
static int failures = 0;
static void check (bool ok, const std::string& what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.c_str()); failures += ! ok; }
static std::string n (double v, int p = 2) { char b[40]; std::snprintf (b, 40, "%.*f", p, v); return b; }
static std::vector<Pair> play (const Settings& s, double note, double held, double seconds, double rate = 48000) { auto e = std::make_unique<Engine>(); e->prepare (rate); std::vector<Pair> y; e->on (note, 0.8, s); for (int i = 0; i < seconds * rate; ++i) { if (i == (int) (held * rate)) e->off ((int) note); y.push_back (e->next (s)); } return y; }
static double peak (const std::vector<Pair>& y, double a = 0, double b = 1e9, double rate = 48000) { double m = 0; for (size_t i = (size_t) (a * rate); i < y.size() && i < b * rate; ++i) m = std::max ({ m, std::abs (y[i].left), std::abs (y[i].right) }); return m; }
int main()
{
    Settings dry; dry.plate = 0; Random r; const double key = 69 + 12 * std::log2 (1421 / 440.);
    {   // Against the measured table: each note's loudest pulse, where and when.
        const auto c = cluster (1421, 1, 0, dry, r); double worst = 0, off = 0; const auto& l = ladders()[1]; double t0 = -1; for (auto& k : l.rungs) { const Pulse* best = nullptr; for (auto& p : c) if (std::abs (p.hz / (1421 * k.ratio) - 1) < 0.012 && (best == nullptr || p.amp > best->amp)) best = &p; if (best == nullptr) { worst = 9; break; } const double mid = best->at + best->seconds / 2; if (t0 < 0) t0 = mid; worst = std::max (worst, std::abs (mid - t0 - k.at)); off = std::max (off, std::abs (best->hz / (1421 * k.ratio) - 1)); }
        check (worst < 0.004 && off < 0.012, "the second measured cluster peaks within s " + n (worst, 4) + " and " + n (100 * off) + "% of the table"); }
    { const auto a = cluster (1421, 1, 0, dry, r), b = cluster (710.5, 1, 0, dry, r); double lo = 1e9, lob = 1e9; for (auto& p : a) lo = std::min (lo, p.hz); for (auto& p : b) lob = std::min (lob, p.hz); check (std::abs (lo / 1421 - 1) < .01 && std::abs (lob / 710.5 - 1) < .01, "the key sets the starting pitch: " + n (lo, 0) + " and " + n (lob, 0)); }
    { auto first = [&] (int way) { auto s = dry; s.ladder = 3; s.way = way; const auto c = cluster (1000, 3, 0, s, r); double early = 0, late = 0; for (auto& p : c) { if (early == 0) early = p.hz; late = p.hz; } return late / early; }; check (first (up) > 1.8 && first (down) < 0.6, "up goes up and down goes down"); }
    { const auto y = play (dry, key, 0.05, 4); check (peak (y) > 0.08 && peak (y) < 0.7, "one short press throws a whole cluster, peak " + n (peak (y))); check (peak (y, 1.2, 1.6) > 0.02 && peak (y, 3.8) < 1e-6, "which finishes by itself"); }
    { for (int c = 0; c < changes; ++c) { auto s = dry; s.throws = 4; s.change = c; s.every = 2.4; auto e = std::make_unique<Engine>(); e->prepare (48000); e->on (key, .8, s); for (int i = 0; i < 48000 * 14; ++i) { if (i == 2000) e->off ((int) key); e->next (s); } check (e->thrownSoFar() == 4 && ! e->busy(), "four throws from one press, change " + std::to_string (c)); } }
    { auto s = dry; s.goOn = true; s.every = 0.5; const auto y = play (s, key, 4, 9); check (peak (y, 3.5, 4) > 0.05 && peak (y, 7.5) < 1e-6, "keep going lasts as long as the key is held"); }
    { auto s = dry; s.under = 1; const auto y = play (s, 57, 5, 9); check (peak (y, 4, 5) > 0.05 && peak (y, 8.5) < 1e-3, "the note underneath is held by the key"); }
    { bool same_ = true; auto s = dry; s.scatter = 0.7; const auto a = play (s, key, .1, 2), b = play (s, key, .1, 2); for (size_t i = 0; i < a.size(); ++i) same_ = same_ && a[i].left == b[i].left; check (same_, "two plays are identical, scattered or not"); }
    { double worst = 0; for (double q : { 44100., 96000. }) worst = std::max (worst, std::abs (20 * std::log10 (peak (play (dry, key, .1, 2, q), 0, 9, q) / peak (play (dry, key, .1, 2))))); check (worst < 1.5, "the same at other sample rates, within dB " + n (worst)); }
    { auto s = Settings(); s.goOn = true; s.every = 0.3; s.linger = 3; s.echo = s.plate = 1; s.under = 1; s.drive = .5; auto e = std::make_unique<Engine>(); e->prepare (48000); for (int k = 0; k < 6; ++k) e->on (50 + 7 * k, 1, s); double top = 0, slowest = 0; const auto t0 = std::chrono::steady_clock::now(); for (int b = 0; b < 1000; ++b) { const auto t1 = std::chrono::steady_clock::now(); for (int i = 0; i < 256; ++i) top = std::max (top, std::abs (e->next (s).left)); slowest = std::max (slowest, std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t1).count()); } const double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count(); check (ms / 5333 < 0.25 && slowest < 5.3, "six keys throwing without stop use " + n (ms / 53.33, 1) + "% of one processor, slowest block ms " + n (slowest)); check (top <= 1, "and never pass full level: " + n (top)); }
    std::printf ("\n%d failure(s)\n", failures); return failures != 0;
}
