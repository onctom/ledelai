# LeDelai

**A vintage analog-style delay pedal for your DAW.**  
Five knobs, a Chorus/Vibrato switch and a chunky chrome footswitch, wrapped in a
worn brushed-aluminium enclosure with a black wedge and red screen print.
LeDelai is an original JUCE 9 plug-in inspired by the look and feel of a famous
70s analog delay pedal.

![LeDelai interface](Docs/screenshot.png)

| Vibrato mode | Bypassed | OverLoad lamp lit |
| --- | --- | --- |
| ![Vibrato mode](Docs/screenshot-vibrato.png) | ![Bypassed](Docs/screenshot-bypass.png) | ![OverLoad](Docs/screenshot-hot.png) |

## Features

- **Authentic bucket-brigade character** – input DC blocking, gentle
  pre-emphasis, soft-saturating write stage and a delay-dependent low-pass that
  darkens long repeats just like an analog bucket-brigade line.
- **20 – 600 ms delay** with a musical taper around 135 ms.
- **Feedback up to 93 %** for everything from single slapbacks to long,
  grimy repeats.
- **Chorus / Vibrato** – switch between a lush modulated echo blended with the
  dry signal and true pitch-wobbling vibrato with no dry signal.
- **Fixed 1.15 Hz modulation oscillator** with a touch of second harmonic for
  an organic, slightly uneven sweep.
- **Level, Blend, Feedback, Delay and Chorus/Vibrato knobs**, all automatable
  from the host.
- **Soft limiter** above the OverLoad threshold keeps runaway feedback in check.
- **Click-free bypass** using an 8 ms crossfade, exposed as the host bypass
  parameter so generic host bypass controls work too.
- **Resizable 4:3 interface** (800 × 600 up to 1920 × 1440) painted at high
  resolution with worn metal, chipped paint and aged red ink.
- **Wide format support** – VST3 and Standalone on Linux, macOS and Windows,
  AU on macOS, and optional LV2 on Linux.

## Quick start

You need CMake 3.22+, a C++20 compiler and JUCE 9.0.7. The build scripts use a
local JUCE checkout at `~/JUCE` (or `%USERPROFILE%\JUCE`) when present and
otherwise fetch JUCE automatically.

```bash
# Linux – release build (VST3 + Standalone)
./Scripts/build-linux.sh

# Linux – debug build with tests and preview tool
./Scripts/build-linux.sh dev

# macOS – universal release build (VST3 + AU + Standalone)
./Scripts/build-macos.sh

# Windows – from a Developer PowerShell for Visual Studio
.\Scripts\build-windows.ps1
```

Or use the CMake presets directly:

```bash
JUCE_DIR=~/JUCE cmake --preset release
cmake --build --preset release --parallel
```

Platform guides with prerequisites, install paths and troubleshooting:

- [Building on Linux](Docs/BUILD-Linux.md)
- [Building on macOS](Docs/BUILD-macOS.md)
- [Building on Windows](Docs/BUILD-Windows.md)

## Controls

| Control | Range | What it does |
| --- | --- | --- |
| **Level** | 0 – 10 | Output volume. 5.5 is unity (0 dB), 10 is +6 dB and 0 mutes. |
| **Blend** | 0 – 10 | Dry/wet balance. 0 is dry only, 10 is wet only. |
| **Feedback** | 0 – 10 | Regeneration from 0 % to 93 %. |
| **Delay** | 20 – 600 ms | Echo time, with 135 ms near the middle of the travel. |
| **Chorus/Vibrato** | 0 – 10 | Depth of the clock modulation, up to 4.5 ms peak. |
| **Mode switch** | Chorus / Vibrato | Chorus keeps the dry signal; Vibrato removes it. |
| **Activate/Bypass footswitch** | Active / Bypassed | Engages or bypasses the effect with a smooth 8 ms crossfade. |

The glowing **Power** lamp shows that the effect is active. The **OverLoad**
lamp flickers when the signal passes the limiter threshold. The rest of the
markings (`Power`, `Echo Out`, `Direct Out`, `Input`, `Chorus`, `Vibrato`)
reproduce the hardware layout as decorative panel print.

Knobs respond to vertical drags, the mouse wheel and double-click reset to
their defaults. Hovering a control shows its current value in a tooltip.

## Using LeDelai in a DAW

- **VST3 (Linux / macOS / Windows):** copy `LeDelai.vst3` into your system or
  user VST3 folder and rescan plug-ins in your host.
- **AU (macOS):** copy `LeDelai.component` into
  `~/Library/Audio/Plug-Ins/Components` and restart your host.
- **Standalone (all platforms):** run the `LeDelai` application for a quick
  audition without a DAW.
- **LV2 (Linux, optional):** build with the `linux-lv2` preset and copy the
  bundle to `~/.lv2`.

Every control is exposed to host automation, including the **Mode** switch
(`Chorus` / `Vibrato`) and the **Bypass** footswitch, which is also returned by
`AudioProcessor::getBypassParameter()`. Full details are in the
[User Guide](Docs/USER-GUIDE.md).

## Testing

```bash
./Scripts/build-linux.sh dev                 # configures, builds and runs ctest
ctest --preset dev --output-on-failure       # re-run the smoke tests
```

The smoke tests cover parameter ranges and formatting, state round-trips,
mono/stereo bus support, host bypass, bit-transparent bypass after the
crossfade, impulse-accurate delay timing, Chorus vs. Vibrato dry handling,
feedback repeats, Level gain, modulation sweep, limiter stability at 44.1, 48,
96 and 192 kHz, and the OverLoad activity signal.

To validate the built VST3 with [pluginval](https://github.com/Tracktion/pluginval):

```bash
pluginval --strictness-level 7 --validate build/release/LeDelai_artefacts/Release/VST3/LeDelai.vst3
```

To regenerate the interface screenshots headlessly (Linux with an X display):

```bash
DISPLAY=:0 ./build/dev/LeDelaiPreview_artefacts/Debug/LeDelaiPreview Docs/screenshot.png 1.5
DISPLAY=:0 ./build/dev/LeDelaiPreview_artefacts/Debug/LeDelaiPreview Docs/screenshot-vibrato.png 1.25 --vibrato
DISPLAY=:0 ./build/dev/LeDelaiPreview_artefacts/Debug/LeDelaiPreview Docs/screenshot-bypass.png 1.25 --bypass
DISPLAY=:0 ./build/dev/LeDelaiPreview_artefacts/Debug/LeDelaiPreview Docs/screenshot-hot.png 1.25 --hot
```

## Project layout

```
Assets/                 Brand logo and embedded fonts with their OFL licences
Docs/                   Build guides, user guide, architecture notes, screenshots
Scripts/                One-step build scripts for Linux, macOS and Windows
Source/
  PluginProcessor.*     JUCE processor, APVTS wiring, host bypass and state
  PluginEditor.*        Aspect-locked, scaling editor shell
  Parameters.*          Parameter layout, ranges, conversions and formatting
  Version.h             Product, company and version constants
  dsp/DelayEngine.*     Bucket-brigade style delay DSP
  ui/                   Theme, knobs, mode switch, footswitch, LEDs, main panel
Tests/SmokeTests.cpp    Dependency-free C++ smoke test suite
Tools/PreviewRender.cpp Off-screen PNG renderer for documentation and CI
.github/workflows/      CI: smoke tests, screenshot rendering, release builds
CMakeLists.txt          Cross-platform build (VST3, Standalone, AU, LV2, tools)
CMakePresets.json       dev, release, linux-lv2, xcode and windows presets
```

More technical detail is available in [Docs/ARCHITECTURE.md](Docs/ARCHITECTURE.md).

## Licence

The source code is released under the [MIT Licence](LICENSE). The oncTom name
and logo are brand assets of oncTom. Barlow Condensed and Quicksand are bundled
under the SIL Open Font License; see `Assets/fonts/`. JUCE is used under its own
licence.

LeDelai is an original project. It is not affiliated with, endorsed by or
sponsored by any pedal manufacturer; the look is a tribute to a famous 70s
analog delay pedal.
