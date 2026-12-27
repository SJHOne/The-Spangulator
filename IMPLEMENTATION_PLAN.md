# The Spangulator (VST3)

**Status:** 0.1.0 built and installed, 2026-12-26; Stephen likes the sound. The rendered window, cards, Play again and Drag as WAV are made, and he likes them. Drawing ladders and the Valve and Metal knobs are in, and he likes how drawing works. Help, About, the manual and a README are in. Public on GitHub, with a release and a place on the web page, as he asked. **From:** Stephen

A short cut to the "electronic spangles" added to the *Doctor Who* theme in 1967. They could probably be made in the Studio; this is the quick way, so one key or click throws a whole cluster, and there are few controls. Only the stepped tone clusters are wanted, not the hiss swell, noise bands or low throb also heard in the example.

## What the example shows
Measured from the first 5 seconds of `Isolated Spangles (Experimental).mp3`: three climbing clusters. It is someone's isolation or remake, not known to be the original, so nothing here proves how the Workshop did it.

- **A ladder of 8 to 12 fixed pitches,** unevenly spaced, about 1421, 1540, 1588, 1705, 1767, 1865, 1990, 2158, 2310, 2650, 3064, 3170 c/s, and 3600 in the third.
- **Each new note peaks about 0.1 s after the last.**
- **Each note comes back every 0.147 s,** swelling over about two repeats, then fading. Notes interlock at about 20 pulses a second.
- **Higher notes** slide up a little within each pulse, and last longer.
- Repeats look like tape echo, but successive ones match only weakly as waveforms, so this is not settled.

## Decided by Stephen, 2026-12-26
- All six trials are great, and the controls must be able to make them all. Presets 1 to 6 do.
- One key press makes each; the key sets the starting pitch. Several clusters come from one press by Throws and Each Throw (faster, another direction, next ladder).

- The window: a dark screen in a piece of studio equipment, each cluster drawn as rising steps that light up as they play.
- Ladders can be drawn on the screen, and there is a tone control.

## Decided in building
- A drawn ladder keeps the timing and loudness of the one it was drawn from, so that moving one step changes only that step. Its pitches are parameters, so cards, songs and presets keep them; choosing a preset replaces it.
- The screen and the strip make no sound: the screen moves the steps, the strip chooses the pitch, and only keys, Play again and the red button play. Stephen asked for this after trying a version that threw at the end of every drag. Shift draws in whole semitones.
- The tone control became two knobs, Valve (added harmonics) and Metal (a ring modulator tuned to the key, not to the steps). At 0 the sound is the approved one, sample for sample.
- No audio from the MP3 is in the plugin: only pitches, times and loudnesses measured from it. The manual must say so plainly.
- The About card is a tribute to Delia Derbyshire, agreed with Stephen. Mark Ayres writes that she made the 1967 version, on the order of Innes Lloyd, over a copy of the 1963 master; and that the separate spangles track has not been found. His own site did not answer, so the link is to the Internet Archive.
- Possible later: repeats made by a real feedback loop, and throws that change as they go.
- The screen fits itself to the cluster, since one spans little more than an octave. The narrow strip beside it has the whole range, and chooses the pitch. The red button throws from there.
- The steps and their lights come from the engine's own tones, not from a copy of the sums in the window. What has not been thrown yet is shown dim; a scattered one is only an example until it is thrown.
- Drag as WAV exports the last phrase, as in Blown Reed, and goes on until every throw is over. Chance is thrown afresh each time, so a loosely scattered cluster differs a little from the one heard.
- The sound of the six examples is unchanged, sample for sample, from the version Stephen approved.

## The plugin, as first proposed
- **A key throws a cluster;** the key sets its lowest pitch, velocity its brightness and level. Also a big button in the window, which can be dragged to draw the climb.
- **Six controls:** Ladder (as measured, or scales and chords), Direction, Speed (free or locked to the song), Length, Slide, Scatter. Then echo and plate.
- **Hold** keeps it going round; letting go lets it fall away.
- Cards, presets, drag as WAV, Help and About, as in the Lampshade Oscillator.
- No tape loops on pegs, no theme tune, no BBC names.

## Order of work
1. Stephen chooses from the trials (`trial/`). 2. Engine in C++, tested against the measured table. 3. Plugin with a plain window. 4. Rendered window. 5. Manual, Help, About.
6. Done: the MP3 is in `E:\Claude\The Spangulator Sources`.
