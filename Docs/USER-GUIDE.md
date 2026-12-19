# LeDelai User Guide

LeDelai recreates the sound and feel of a classic bucket-brigade analog delay
pedal in a plug-in. This guide explains the controls, the signal path and a few
starting points for finding your own sounds.

## Installation

| Platform | Format | Where to put it |
| --- | --- | --- |
| Linux | VST3 | `~/.vst3/LeDelai.vst3` or `/usr/local/lib/vst3/LeDelai.vst3` |
| Linux (optional) | LV2 | `~/.lv2/LeDelai.lv2` |
| macOS | VST3 | `~/Library/Audio/Plug-Ins/VST3/LeDelai.vst3` |
| macOS | AU | `~/Library/Audio/Plug-Ins/Components/LeDelai.component` |
| Windows | VST3 | `C:\Program Files\Common Files\VST3\LeDelai.vst3` |
| All | Standalone | Run the `LeDelai` application from the build folder or an install location of your choice |

After copying the plug-in, rescan plug-ins (or restart the host). LeDelai
supports mono-to-mono and stereo-to-stereo signal paths at sample rates from
44.1 kHz up to 192 kHz. It introduces no latency.

## Interface overview

The front panel follows the classic pedal layout:

- **Top strip** – decorative `Power`, `Echo Out`, `Direct Out` and `Input`
  markings, the **Power** jewel lamp, and the **Chorus / Vibrato** slide switch.
- **Brushed metal area** – the **Level**, **Blend**, **Feedback** and **Delay**
  knobs, each with a red graduated scale, plus the **OverLoad** lamp.
- **Black wedge** – the red **ANALOG** badge, the chrome LeDelai wordmark, the
  **Chorus-Vibrato** modulation depth knob, the **Activate/Bypass** chrome
  footswitch and a small oncTom badge.

The window is resizable. It keeps a 4:3 aspect ratio and scales smoothly from
800 × 600 to 1920 × 1440; the default size is 1280 × 960.

## Controls

### Level (0 – 10, default 5.5)

Sets the output volume of the whole effect, both dry and wet.

| Knob | Output |
| --- | --- |
| 0 | Mute |
| 5.5 | Unity gain (0.0 dB) |
| 10 | +6 dB |

The taper is slightly non-linear so small adjustments near unity feel even.
The level is applied *before* the soft limiter, so pushing Level into the
OverLoad zone gently rounds peaks rather than clipping them.

### Blend (0 – 10, default 5.0)

Controls the dry/wet mix in **Chorus** mode.

- **0** – dry signal only (no echo).
- **5** – equal parts dry and delayed signal.
- **10** – delayed signal only.

In **Vibrato** mode the dry signal is always removed, so Blend acts as a wet
level control: at 0 there is no output, at 5 the echo is half level, and at 10
it is full level.

### Feedback (0 – 10, default 3.0)

Feeds the filtered, delayed signal back into the bucket-brigade input stage.
The regeneration gain rises from 0 % at knob 0 to 93 % at knob 10.

- **0 – 2** – single slapback or a hint of ambience.
- **3 – 5** – classic repeating echoes that fade naturally.
- **6 – 8** – long, dense trails; each repeat is softer and darker than the last.
- **9 – 10** – near-endless washes that sit on the edge of self-oscillation.
  The saturating write stage and the output limiter keep the result musical and
  bounded even at maximum settings.

### Delay (20 – 600 ms, default 300 ms)

Sets the echo time. The control uses a skewed taper centred around 135 ms, so
short slapback and chorus-range times get most of the knob travel and the long
delay range is easy to dial precisely.

Changing Delay while audio is running glides the read pointer over about
45 ms, producing a smooth tape-like pitch bend instead of a click.

### Chorus/Vibrato (0 – 10, default 2.5)

Sets the depth of the bucket-brigade clock modulation, from 0 ms to 4.5 ms
peak. The modulation oscillator always runs at a fixed 1.15 Hz with a small
amount of second harmonic for an organic, slightly uneven sweep.

- Turn it fully down for a pure, static analog delay.
- Around 2 – 4 you get a gentle chorus shimmer on the repeats.
- Higher settings produce obvious detuning and wow.

### Mode switch (Chorus / Vibrato, default Chorus)

- **Chorus** (switch left) – the dry signal stays in the mix, so the modulated
  echo blends with it for a rich, swirling chorus. The depth of the movement is
  controlled by the **Chorus/Vibrato** knob.
- **Vibrato** (switch right) – the dry signal is removed, leaving only the
  modulated echo. You hear pitch wobble with no dry signal to mask it, the
  classic vibrato behaviour of a modulated analog delay.

The switch is also available as the host parameter **Mode** (`Chorus` /
`Vibrato`).

### Activate/Bypass footswitch (default Active)

Toggles the effect. **ACTIVATE** is printed in red when the effect is on;
**BYPASS** lights up red when it is bypassed. Switching uses an 8 ms crossfade
between the processed signal and the untouched dry input, so there are no
clicks or pops.

LeDelai exposes this footswitch as its host bypass parameter, so generic host
bypass buttons and automation lanes move the same switch.

### Lamps

- **Power** – glows warm red while the effect is active and fades out when
  bypassed.
- **OverLoad** – flashes orange when the signal reaches the limiter threshold
  and fades over a few hundred milliseconds. It is a handy visual warning that
  Level, Blend or Feedback are driving the delay stage hard.

## Interaction

- **Rotate a knob:** drag up or down, or use the mouse wheel.
- **Fine adjustment:** the drag is scaled to 260 px of travel across the full
  range, and clicking a knob gives it keyboard focus so arrow keys can nudge
  the value where the host forwards key presses.
- **Reset to default:** double-click a knob.
- **Tooltips:** hover a knob, the mode switch or the footswitch to see the
  current value.
- **Host automation:** all seven parameters are automatable. Parameter values
  are smoothed internally, so automation steps do not click.

## Sound design starting points

| Sound | Level | Blend | Feedback | Delay | Chorus/Vibrato | Mode |
| --- | --- | --- | --- | --- | --- | --- |
| Subtle slapback | 5.5 | 3.0 | 1.5 | 110 ms | 0.0 | Chorus |
| Lush chorus echo | 5.8 | 5.0 | 4.0 | 340 ms | 3.5 | Chorus |
| Classic long repeats | 5.5 | 5.0 | 5.0 | 420 ms | 2.0 | Chorus |
| Seasick vibrato lead | 5.5 | 10.0 | 3.0 | 280 ms | 4.5 | Vibrato |
| Ambient wash | 5.0 | 7.0 | 8.5 | 580 ms | 3.0 | Chorus |
| Near self-oscillation | 4.5 | 6.0 | 10.0 | 250 ms | 2.5 | Chorus |

*Note: on the factory calibration, Level 5.5 is unity. Reduce Level slightly
when using very high Feedback and Blend settings to leave headroom.*

## How it works

```
input ──► DC blocker ──► pre-emphasis ──► soft saturating write stage ──► delay line
                                             ▲                               │
                                             │              Catmull-Rom fractional tap
                                             │                               ▼
                                             └──── feedback ◄── wet DC ◄── 2-pole low-pass
                                                                             │
dry ─────────────────────────────────────────────────────────────────────────┤
                                                                             ▼
                                                     Chorus: dry*(1-wet) + wet*blend
                                                     Vibrato: wet*blend (no dry)
                                                                             │
                                                                             ▼
                                                      Level ──► soft limiter ──► bypass crossfade
```

The delay line is a circular buffer read with Catmull-Rom cubic interpolation,
which keeps the moving modulation tap smooth. The low-pass cutoff follows the
delay time: bright and open around 7 kHz at 20 ms, growing darker to about
3 kHz at 600 ms, like a bucket-brigade device clocked more slowly for longer
delays. Each pass around the feedback loop adds another stage of that low-pass,
so repeated echoes naturally lose their top end.

## Compatibility notes

- Latency is zero; the plug-in does not report any delay to the host.
- DSP runs in double precision for envelope and filter coefficients and float
  samples for audio, with denormals disabled.
- State is saved as JUCE XML through the host, including the mode and bypass
  switches.
- The OverLoad lamp is driven by a lock-free atomic value, so it is safe to
  read from the message thread.

## Troubleshooting

**The editor looks blurry at a large size.**  
The interface is painted into a cached bitmap at 1.4× the design resolution
and then scaled. At sizes above roughly 1800 px wide the artwork softens a
little; this is intentional and matches the worn print look.

**There is no echo in Vibrato mode at low Blend settings.**  
In Vibrato the dry signal is removed, so Blend acts as an output level for the
echo. Raise Blend or switch back to Chorus.

**The OverLoad lamp stays on.**  
It holds bright for a moment and decays over roughly a second. If it stays lit
constantly, lower Level, or reduce Blend/Feedback.

**The plug-in is silent when bypassed.**  
Bypass passes the untouched input to the output, so check the host track and
routing first. Also confirm Level is not at zero while the effect is active.

**A DAW does not list the plug-in.**  
Make sure the plug-in matches your host architecture (64-bit on desktop), that
you copied the whole bundle/folder rather than a single file, and rescan. On
macOS you may need to approve the plug-in in Privacy & Security the first time
it is loaded.
