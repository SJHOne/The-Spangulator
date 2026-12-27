# The Spangulator VST3

One key throws a whole cluster of climbing tones, in the manner of the "electronic spangles" that Delia Derbyshire laid over the *Doctor Who* theme in 1967. No recordings are used: every sound is made by code. It does not play the theme.

![The window](manual/images/window.jpg)

**[The manual (PDF)](manual/The%20Spangulator%20Manual.pdf)**

An early version. The plan is `IMPLEMENTATION_PLAN.md`.

- **Twelve ladders:** three measured from a recording that may not be the original, the rest in scales, chords and harmonics.
- **Draw your own** on the screen, whose steps light up as they sound.
- **Several throws from one key:** the same, faster, in another direction, or up the next ladder.
- **Tone and treatments:** valve, metal, tape echo and plate.
- **Eight cards** keep whole sounds in the song. **Drag as WAV** takes your last phrase to a folder or a track.

How the 1967 version was made is told in [Mark Ayres's history of the theme](https://web.archive.org/web/20091220092529/http://markayres.rwsprojects.co.uk/DWTheme.htm).

## Install
Download the zip from [Releases](https://github.com/SJHOne/The-Spangulator/releases/latest), and copy the `The Spangulator.vst3` folder from it to `%LOCALAPPDATA%\Programs\Common\VST3`. It needs 64-bit Windows 10 or later, and is not digitally signed.

## Code
- `dsp/` the ladders, throws and treatments, plain C++17, no JUCE · `plugin/` JUCE 9 plugin and window
- `art/` the Blender script for the window's pictures. Blender is needed only to change them: `blender -b --factory-startup -P art/bench.py -- build/art`, then `python art/pack.py build/art` (needs Pillow)
- `manual/` the manual: `manual/build.py` says how it is made (needs Pillow, pypdf, and Chrome or Edge)
- `trial/` the first sketches of the sound, in Python
- `tests/` engine and plugin tests, and one that draws in a host window

## Building
For 64-bit Windows 10 or later: Visual Studio 2022 C++ tools with CMake. The first build downloads JUCE 9.0.7, unless `-DFETCHCONTENT_SOURCE_DIR_JUCE=` names a copy.

    cmake -S . -B build/full -G "Visual Studio 17 2022" -A x64
    cmake --build build/full --config Release --parallel

`release/Make release.bat` builds, tests, packs, and puts a draft release on GitHub.

## Licence
GNU AGPL, version 3: see `LICENSE` and `NOTICE`. An independent tribute, not made or endorsed by the BBC.
