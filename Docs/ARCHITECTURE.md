# LeDelai Architecture

This document describes how LeDelai is put together: parameters, DSP, GUI,
asset pipeline, build targets and tests.

## High-level structure

```
LeDelaiAudioProcessor            juce::AudioProcessor
 ├─ juce::AudioProcessorValueTreeState (7 parameters)
 ├─ dsp::DelayEngine               real-time audio processing
 └─ LeDelaiAudioProcessorEditor    juce::AudioProcessorEditor
      └─ ui::MainPanel             1280 × 960 fixed design canvas, scaled as one piece
           ├─ ui::VintageKnob × 5  rotary sliders with APVTS attachments
           ├─ ui::ModeSwitch       Chorus / Vibrato toggle
           ├─ ui::FootSwitch       Activate / Bypass toggle
           ├─ ui::LedIndicator × 2 Power and OverLoad lamps
           ├─ cached artwork       procedural 1.4× bitmap of the whole pedal
           └─ juce::TooltipWindow (owned by the editor)
```

The processor and editor communicate only through the APVTS and one lock-free
atomic (`DelayEngine::getOverloadActivity()`), so no locks are taken on the
audio thread.

## Source map

| File | Responsibility |
| --- | --- |
| `Source/Version.h` | Product name, company, version constants |
| `Source/Parameters.h/.cpp` | Parameter IDs, defaults, ranges, physical conversions and display formatting; `createParameterLayout()` |
| `Source/dsp/DelayEngine.h/.cpp` | Complete bucket-brigade style delay DSP |
| `Source/PluginProcessor.h/.cpp` | JUCE processor, bus layout, APVTS, state, host bypass |
| `Source/PluginEditor.h/.cpp` | Editor shell, aspect-locked scaling and tooltip window |
| `Source/ui/Theme.h/.cpp` | Palette, layout constants, embedded typefaces, logo, text helpers, wedge and chrome rendering |
| `Source/ui/Knob.h/.cpp` | `VintageKnob` rotary control |
| `Source/ui/ModeSwitch.h/.cpp` | Sliding Chorus/Vibrato switch |
| `Source/ui/FootSwitch.h/.cpp` | Chrome stomp footswitch |
| `Source/ui/Led.h/.cpp` | Power and OverLoad jewel lamps |
| `Source/ui/MainPanel.h/.cpp` | Cached face plate artwork, control layout, APVTS attachments |
| `Tools/PreviewRender.cpp` | Off-screen editor renderer (also drives the OverLoad lamp) |
| `Tests/SmokeTests.cpp` | Dependency-free smoke tests |

## Parameters

All parameters live in `Source/Parameters.h/.cpp`. IDs are stable strings:

| ID | Host name | Type | Range | Default | Display |
| --- | --- | --- | --- | --- | --- |
| `level` | Level | float, linear | 0 – 10, step 0.01 | 5.5 | `0.0 dB`, `+6.0 dB`, `-inf dB` |
| `blend` | Blend | float, linear | 0 – 10, step 0.01 | 5.0 | `50 %` |
| `feedback` | Feedback | float, linear | 0 – 10, step 0.01 | 3.0 | `30 %` |
| `delay` | Delay | float, skewed | 20 – 600 ms, step 0.1 | 300 ms | `300 ms` |
| `modulation` | Chorus/Vibrato | float, linear | 0 – 10, step 0.01 | 2.5 | `25 %` |
| `vibrato` | Mode | bool | Chorus (false) / Vibrato (true) | false | `Chorus` / `Vibrato` |
| `bypass` | Bypass | bool | Active (false) / Bypassed (true) | false | `Active` / `Bypassed` |

The `delay` range uses `NormalisableRange::setSkewForCentre (135 ms)`.

### Physical conversions

| Knob | Formula | Notes |
| --- | --- | --- |
| Level | `2.0 * (x/10)^1.16` | 5.5 ≈ unity, 10 = +6 dB, 0 = 0 |
| Blend | `x/10` | wet proportion (Chorus) / wet level (Vibrato) |
| Feedback | `0.93 * (x/10)^1.35` | 0 – 0.93 |
| Delay | parameter is already in ms | clamped to 20 – 600 ms in the engine |
| Chorus/Vibrato | `(x/10) * 4.5 ms` | peak delay modulation depth |

The Level parameter also accepts text input in dB and converts back to the knob
value.

### Host bypass

`LeDelaiAudioProcessor::getBypassParameter()` returns the `bypass` parameter
itself. A host bypass command therefore moves the panel footswitch and goes
through the same 8 ms click-free crossfade as a click on the chrome switch.

## DSP engine (`dsp::DelayEngine`)

### Preparation

`prepare (sampleRate, maximumBlockSize)` clamps the sample rate to
8 kHz – 384 kHz and allocates per-channel circular buffers to the next power of
two above `(0.6 + 0.0045 + 0.01) * sampleRate` samples. At 48 kHz this is 65 536
samples; at 192 kHz it is 131 072 samples. All processing after `prepare` is
allocation-free.

`reset()` clears delay lines, filters and the LFO phase, and snaps every
smoother to its target so no stale ramp replays.

### Per-sample flow (per channel)

1. **Dry input** `dry` is read from the buffer.
2. **Delayed tap** is read *before* the new sample is written, with the total
   delay `delaySmoothing + lfo * depthSmoothing` clamped to the buffer.
   Catmull-Rom cubic interpolation provides the fractional read position.
3. **Delay-dependent low-pass**: two cascaded one-pole sections. The cutoff is
   interpolated exponentially between 7 kHz at 20 ms and 3 kHz at 600 ms:
   `cutoff = 3000 * (7000/3000)^(1 - delayNorm)`.
4. **Wet DC blocker** (12 Hz) removes residual offset before mixing/feedback.
5. **Input conditioning**: DC blocker (10 Hz) and pre-emphasis
   `emphasized = dc + 0.35 * (dc - lowpass(dc, 250 Hz))`.
6. **Bucket-brigade write stage**:
   `bbdInput = tanh(0.9 * (emphasized + feedback * wet)) / 0.9`, written to the
   circular buffer.
7. **Mix**: `dryGain = (1 - wetMix) * (1 - vibratoMix)`,
   `wetGain = wetMix`, `mixed = level * (dryGain * dry + wetGain * wet)`.
   The vibrato smoother crossfades the dry signal out over 20 ms.
8. **Soft limiter**: transparent below 0.82; above that,
   `0.82 + 0.18 * tanh((|x| - 0.82) / 0.18)` approaches a ceiling of 1.0.
9. **Bypass crossfade**: `output = limited + (dry - limited) * bypassMix`.
   At `bypassMix == 1` the output is bit-identical to the input sample.
10. **Modulation oscillator**: a phase accumulator at 1.15 Hz advances every
    sample; `lfo = (sin(2πp) + 0.04 * sin(4πp + 0.5)) / 1.04`.

### Smoothing

| Parameter | Smoothing time |
| --- | --- |
| Level | 15 ms |
| Blend | 15 ms |
| Feedback | 18 ms |
| Delay | 45 ms |
| Modulation depth | 30 ms |
| Vibrato mix | 20 ms |
| Bypass mix | 8 ms |

All smoothers are `juce::SmoothedValue<float, Linear>` updated once per
sample, so parameter steps and automation cannot click.

### OverLoad activity

At the end of each block, if the pre-bypass mix peak exceeded 0.82, the hold
value is set to 1.0; otherwise it decays by `0.85^(blockSize / 256)`. Values
below 0.0005 snap to zero. The result is stored in a relaxed atomic read by
the editor's 30 Hz LED timer.

### Channels and bus layout

The engine processes up to two channels. `isBusesLayoutSupported()` accepts
only mono-in/mono-out and stereo-in/stereo-out. Any extra output channels the
host provides are cleared.

## GUI

### Design canvas and scaling

Everything is authored on a fixed **1280 × 960** canvas (constants in
`ui::layout`). `MainPanel` always has those logical bounds. The editor's
`resized()` applies a single `AffineTransform` to scale and centre the panel
inside a 4:3 aspect-locked window (800 × 600 minimum, 1920 × 1440 maximum).
JUCE transforms child component hit-testing and painting, so knobs, switches
and tooltips all stay aligned at any size.

### Cached artwork

Procedural noise, brushing, scratches and print wear are expensive, so
`MainPanel` renders the complete static face once into an ARGB bitmap at
`1.4 × 1280 × 960` (`kArtworkScale`) and reuses it in `paint()`. This happens
lazily on first `resized()` (or via `refreshArtwork()`).

Layers painted into the cache, in order:

1. Dark studio backdrop with warm light, grain and vignette.
2. Folded-aluminium enclosure with extruded body, shadow and bevels.
3. Clipped face plate: brushed aluminium, cloudy reflections, vertical grain,
   grime, smudges and pits.
4. Raised top strip with seam shadow.
5. Hardware: three top screws, DC jack, three 1/4" jacks, two bottom screws.
6. Black diagonal wedge: satin paint, wear, chipped edges exposing bare metal,
   red ANALOG badge, chrome LeDelai wordmark, footer tagline, embedded oncTom
   logo badge.
7. Red tick rings around all five knob positions (on metal and on black).
8. Screen-printed legends: top labels, knob labels, OverLoad, rotated
   `Echo / Chorus / Vibrato` along the diagonal.
9. Final hairlines, corner grime, inner edge shading and rim highlight.
10. Outer rim and a small chipped corner on the case.

The random generator is seeded deterministically, so the artwork is identical
on every run and platform.

### Live controls

- **VintageKnob** derives from `juce::Slider` (`RotaryVerticalDrag`, no text
  box) and paints a fluted bakelite skirt (76 rotating ridges), raised lathe-cut
  cap, cream pointer, wear specks and a hover/focus halo. The angle is derived
  from `valueToProportionOfLength` across `-135° … +135°`. Double-click resets
  to the factory default.
- **ModeSwitch** and **FootSwitch** derive from `juce::Button` with
  `setClickingTogglesState (true)`, animated by a 60 Hz timer for the lever
  slide and stomp depression. Before they are on screen for the first time
  (e.g. off-screen preview rendering) they snap to the host value.
- **LedIndicator** is a timer-driven jewel lamp with warm bloom, chrome bezel,
  glass highlight and filament core. The Power lamp follows bypass; the
  OverLoad lamp follows the engine atomic.
- All controls are bound to the APVTS with `SliderAttachment` or
  `ButtonAttachment` created in `MainPanel`'s constructor.
- `juce::TooltipWindow` is owned by the editor; controls override
  `getTooltip()` to show their current value.

### Embedded assets

`juce_add_binary_data(LeDelaiAssets ...)` embeds the following at compile time:

| File | Generated symbol | Use |
| --- | --- | --- |
| `Assets/onctom_logo.png` | `onctom_logo_png` | Brand badge on the panel and plug-in icon |
| `Assets/fonts/BarlowCondensed-Medium.ttf` | `BarlowCondensedMedium_ttf` | Printed legends (medium weight) |
| `Assets/fonts/BarlowCondensed-SemiBold.ttf` | `BarlowCondensedSemiBold_ttf` | Printed legends |
| `Assets/fonts/BarlowCondensed-SemiBoldItalic.ttf` | `BarlowCondensedSemiBoldItalic_ttf` | Italic helper |
| `Assets/fonts/Quicksand_Bold.ttf` | `Quicksand_Bold_ttf` | Chrome wordmark and ANALOG badge |
| `Assets/fonts/Quicksand_Medium.ttf` | `Quicksand_Medium_ttf` | Footer tagline |

No fonts need to be installed on the user's system. Typefaces are created once
via `juce::Typeface::createSystemTypefaceFor` from the embedded bytes.

### Text rendering

- `drawSpacedText()` lays out text character by character with an explicit
  pixel tracking value (used for the screen-printed look).
- `drawPrintedText()` combines that with a dark drop edge and subtle ink shadow.
- `makeTextPath()` converts text to outlines using `juce::GlyphArrangement`.
- `drawChromeLegend()` renders the brand wordmark as an outlined path: cast
  shadow, extruded dark side wall, dark keyline, multi-stop chrome gradient
  and an internal bevel highlight.

## Build system

`CMakeLists.txt` requires CMake 3.22+, C++20 and JUCE 9.0.7. JUCE resolution
order:

1. `JUCE_DIR` environment variable / cache variable.
2. `~/JUCE` (or `%USERPROFILE%\JUCE`).
3. `FetchContent` of `juce-framework/JUCE` tag `9.0.7`.

Targets:

| Target | Preset | Description |
| --- | --- | --- |
| `LeDelai` (shared code + `LeDelai_VST3` + `LeDelai_Standalone`, plus `LeDelai_AU` on Apple) | `release`, `dev`, `xcode`, `windows` | The plug-in |
| `LeDelai` + LV2 format | `linux-lv2` | Linux LV2 bundle |
| `LeDelaiPreview` | `dev` | Console app that creates the editor and writes a PNG |
| `LeDelaiTests` | `dev` | Console smoke-test executable registered with CTest |

Plug-in metadata: company `oncTom`, bundle id `com.onctom.ledelai`,
manufacturer code `Onct`, plug-in code `Ldly`, VST3 category `Fx|Delay`,
version `1.0.0`.

`LeDelaiPreview` is compiled with `JUCE_MODAL_LOOPS_PERMITTED=1` so it can pump
the message loop briefly while the LED and switch timers settle.

## Tests

`Tests/SmokeTests.cpp` is a single dependency-free executable with a small
check harness (no Catch2/GoogleTest fetch required). It links the same sources
as the plug-in. The ten test groups are:

1. **Parameters, conversions and metadata** – IDs, names, defaults, ranges,
   skew, conversion formulas, display strings, host bypass identity.
2. **APVTS state round trip** – save, restore into a fresh processor, reject
   invalid blobs.
3. **Buses and host bypass parameter** – accepted layouts, bypass through the
   host parameter, transparency during bypass, echo returns when re-enabled.
4. **Bypass transparency and crossfade** – bit-exact dry path at
   `bypassMix == 1`, click-free transition back to active.
5. **Delay timing, dry removal and Chorus/Vibrato** – impulse arrives exactly
   at 4800 samples for a 100 ms delay at 48 kHz; Chorus keeps half the dry
   signal, Vibrato removes it.
6. **Feedback repeats and decay** – repeats occur at multiples of the delay
   time, decay each round, vanish at zero feedback, and grow with feedback.
7. **Level gain, mute and unity default** – 1× and 2× gain, mute, bypass
   transparency, and unity at the default 5.5 through the processor.
8. **Modulation oscillator** – the echo tap moves off the static delay position
   when depth is non-zero.
9. **Stability across sample rates** – 44.1, 48, 96 and 192 kHz at maximum
   Level/Blend/Feedback/Modulation; every sample stays finite and below the
   limiter ceiling; the 600 ms delay works at each rate.
10. **OverLoad lamp activity** – quiet material leaves it off, hot material
    lights it, it decays after silence, `reset()` clears it, and the processor
    reports it.

Run them with:

```bash
ctest --preset dev --output-on-failure
```

## Formatting and conventions

- C++20, four-space indentation, Allman braces, `camelCase` functions and
  `PascalCase` types. JUCE style follows the surrounding JUCE codebase.
- User-visible strings are plain ASCII; the bullet in the footer tagline is
  constructed with `juce::CharPointer_UTF8` so no source-encoding assumptions
  are made.
- No allocations, locks, file I/O or logging occur in `processBlock()` or
  `DelayEngine::process()`.
