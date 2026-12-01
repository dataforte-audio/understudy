# Understudy

<p align="center">
  <img src="screenshot.png" alt="Understudy GUI" width="285">
</p>

Faust-based emulation of the **BOSS OC-2 Octave** (1982) as an LV2 (with a
modgui), VST3 and CLAP plugin and a standalone JACK app, with a scalable
GUI that recalls the original pedal.

The OC-2 is the pedal that put the analog octave down on the map: two
octaves down and one octave down, mixed with the direct signal through
three knobs, in the brown compact enclosure that stayed in production
from 1982 to 2003. It is monophonic by design: it tracks one note and
glitches on chords and on the lowest notes, and that behaviour — not a
clean pitch shifter — is what players reach for it.

The interesting part of the circuit is that the octaves are **not**
synthesised from a divided square wave. A CMOS flip-flop switches a
2SK30 JFET on and off every second input cycle, which flips the gain of a
differential amplifier between +0.497 and −0.574. The boosted guitar
signal itself is inverted every other cycle and its period doubles; the
result keeps the original's harmonic shape (fundamental at f/2 plus 3f/2,
5f/2 …) instead of sounding like a buzzy synth. That is why the OC-2
"plays" like the guitar.

## Signal path

Modelled on the **BOSS OC-2 Service Notes** (May 10 1982, first edition),
cross-checked against the well-known [hobby-hour redraw][hh] and against
[Toshi's KiCad redraw][toshi] of the same circuit (which resolves the
FET-switched divider and the BA634 → CD4027 substitution), plus the
analysis in the diystompboxes "Chopped Boss OC-2" thread and Champion
Leccy's schematic walk-through:

```
in ─► Q1 2SK30 follower ─► IC1 boost ─► ┌─────────────────────── direct ─────┐
      (R1 10k, C1 22n,      (1+R7/R6,   │                                       │
       R3 1M: 7.2 Hz)        4.7x >5.9Hz)                                     │
                           │  │  │                                            │
                           │  │  └─► tracker ─► 4013 flip-flops ─► FET gates   │
                           │  │        (723 Hz / 482 Hz LP,                     │
                           │  │         peak hold, comparators)                 │
                           │  └─► IC5b divider (±0.497/∓0.574) ─► LP 329 Hz ─► OCT 1 ─┐
                           │                                                      │
                           └────► IC4b divider (f/4) ─► LP 154 Hz ─► OCT 2 ──────┤
                                                                                  │
                   three 100k B pots into Q2's base (R20 1M, C8 47n) ──► Q2 ──► out
```

* **Input buffer** — Q1 is a 2SK30A source follower: R1 10k and C1 22n
  into the 1 M gate resistor (7.2 Hz highpass), R2 10k in the source.
* **Boost** — IC1 is a non-inverting stage with 1 + R7/R6 = 4.7 above
  5.9 Hz (R7 10k, R6 2.7k, C3 10 µF). It exists to drive the tracking
  circuit; the direct path is taken before it and the octave paths after.
* **Divider** — IC5b/IC4b is a difference amplifier: R44/R54 47k into
  the − input, R45/R53 47k into the + input, R43/R55 27k feedback, and
  R49/R52 100k from the + input to the bias rail. The flip-flop shorts
  that 100k leg through the 2SK30 (Q8/Q7), so the stage is a
  non-inverting amplifier at +0.497 with the FET off and an inverting
  one at −0.574 with it on. Two cycle-by-cycle gains double the period
  and keep the waveform.
* **Filters** — R42 22k with C28 22n (329 Hz) after the first divider,
  R56 22k with C32 47n (154 Hz) after the second. R41/R57 330k, R40/R58
  330k, C26/C31 and C27/C30 bootstrap the followers' input capacitance;
  with an ideal op-amp they do not change the response.
* **Tracking** — R8 22k/C21 10n (723 Hz), then R10 33k/C20 330p and
  R32 33k/C18 10n with R31 68k (482 Hz, ×0.67). The LM324 precision
  rectifiers charge the 1 µF peak-hold capacitors, and the comparators'
  threshold is derived from that peak. A rising edge toggles the first
  4013 flip-flop (f/2), every second edge the second (f/4).
* **Mixer** — three 100 kB linear pots (OCT 2, DIRECT LEVEL, OCT 1)
  whose wipers feed 100 k summing resistors into Q2's base, held at bias
  by R20 1M. The pots load the summing node, so turning one up ducks the
  others.
* **Output** — C8 47n into Q2, a 2SC732 emitter follower (R15 10k),
  C11 1 µF and R16 1k.

## Controls

| control | range | what it does |
|---|---|---|
| **OCT 2** | 0–10 | level of the signal two octaves down |
| **DIRECT** | 0–10 | level of the buffered direct signal |
| **OCT 1** | 0–10 | level of the signal one octave down |

All three are 100 kB linear pots, i.e. positions 0–10 as on the pedal
(7 o'clock … 5 o'clock). The panel layout follows the original: the two
large octave knobs flank a small DIRECT LEVEL knob under the CHECK lamp.

With all three at minimum there is no output, exactly as the owner's
manual says. The octave paths are heavily low-passed, so OCT 2 on the
low strings is a growl rather than a sub: that is the pedal.

## Tracking

The dividers are clocked by the pedal's own tracking chain, not by an
ideal zero-crossing detector:

* the comparators see the boosted signal band-limited to about 500 Hz,
  so the fundamental dominates and the division follows the note;
* the comparator threshold is 5 % of the peak-held envelope, which keeps
  the square's duty near 50 % and lets quiet notes track;
* the envelope's ~100 ms release holds the threshold through the note's
  decay, like the pedal's 1 µF hold capacitors.

Consequences, all of them audible in the original: single notes from
about E1 (41 Hz) to E5 (659 Hz) divide cleanly; chords and inharmonic
intervals make the divider stutter (a minor third gives an irregular,
wobbling octave); a note that starts with a transient can flip the first
cycle. Above ~600 Hz the octave gets quieter as the input filter rolls
the fundamental off, and the manual's advice — roll the guitar's tone
down for the low notes — holds here too.

## Presets

The preset table is data: `presets/understudy.json` → `make presets` →
`plugins/Understudy/Presets.hpp` (DPF programs → LV2 `presets.ttl` and
the VST3/CLAP program lists). No artist settings are published for the
OC-2, so these are house settings; the sources column says what each one
is for.

| preset | OCT 2 | DIRECT | OCT 1 | notes |
|---|---|---|---|---|
| Classic Octave | 0 | 7 | 6 | the default: one octave under the note |
| Octave Only | 0 | 0 | 10 | the service notes' set-up test, octave alone |
| Sub Bass | 10 | 2 | 0 | two octaves down, a little direct for definition |
| Bass Doubler | 3 | 5 | 8 | fat low octave with a touch of the second |
| Wes Octave | 0 | 8 | 7 | octave-unison phrasing |
| Organ Stack | 7 | 4 | 7 | both octaves up, direct under them |
| Direct Only | 0 | 10 | 0 | the buffered direct path, for level matching |
| Wobble | 6 | 0 | 4 | octave-heavy, tracking artifacts up front |

## GUI

The pedal is drawn with **cairo** in `plugins/Understudy/Artwork.hpp` in
a fixed 285 × 440 design space and scaled to the window (aspect ratio
kept, resizable from 0.5×, HiDPI aware). Knobs drag (Shift: fine), take
the mouse wheel and reset on double-click; the footswitch toggles
bypass with a 10 ms crossfade. The "dataforte" maker line is the Bitcount
Grid Double wordmark baked into `BrandPath.hpp` by `tools/gen_brand.py`
(needs fontTools), so the GUI and the modgui match on machines without
the font.

The **modgui** in `modgui/` is rendered from the same artwork by
`tools/render_modgui.cpp` (`make modgui`): film strips at 2×, a static
faceplate, the LED strip and the footswitch hotspot. The controls are
placed at whole CSS pixels and sit above mod-ui's full-pedal drag handle
(`z-index`), both checked by `make test-modgui`.

Linux GUIs are `ui:X11UI`; on Wayland they run through XWayland (LV2 has
no Wayland UI type).

## Building

```bash
git clone --recursive <this repo>
make                      # LV2 + VST3 + CLAP + JACK app into bin/
make NOUI=true            # DSP only (no cairo/X11)
make test-all             # DSP, CLAP, UI (Xvfb) and modgui (Chrome) tests
make install INSTALL_DIR=~/.lv2
make install-all INSTALL_DIR=~/.lv2 VST3_DIR=~/.vst3 CLAP_DIR=~/.clap BIN_DIR=~/.local/bin
```

Requirements: DPF (submodule), a C++17 compiler, libcairo2-dev (for the
UI), and for regenerating the checked-in sources: faust + the guitarix
`dsp2cc` (`make dsp`), fontTools (`make brand`), Python 3
(`make presets`), Xvfb + XTest (`make test-ui`), Chrome + PIL
(`make test-modgui`).

`make test` checks the model against the service notes: DIRECT +2.0 dB,
OCT 1 −1.0 dB and OCT 2 −4.5 dB at 600 Hz with one pot at maximum; the
octave's period is exactly doubled from 41 Hz to 659 Hz; a minor-third
chord does not divide cleanly; the pots load each other; bypass is exact;
silence is silent; 44.1–192 kHz are stable. Measured CPU is **0.25 % of
an x86-64 core** at 48 kHz (256-sample blocks, all pots up).

## Layout

```
src/understudy.dsp      DSP (Faust); src/understudy.cc is generated by dsp2cc
src/understudy.h        PortIndex (dsp2cc binds controls by it)
plugins/Understudy/     DPF wrapper, cairo UI, artwork, presets header
tools/                  modgui renderer, brand and preset generators
tests/                  LV2 harness, CLAP check, UI driver, modgui check
presets/understudy.json presets and defaults (the source of truth)
modgui/                 generated modgui (checked in)
```

## Deviations and estimates

Everything below is deliberate; the tone and the tracking follow the
circuit, the numbers below are where a scan or a measurement left room.

* **Mixer/output gain.** The scanned schematic does not resolve the
  summing network's real gain (the pot returns and the stage's feedback
  are ambiguous between the redraws). The path levels are therefore
  calibrated to the **service-notes set-up table** (DIRECT +2.0 dB,
  OCT 1 −1.0 dB, OCT 2 −4.5 dB at 600 Hz, one pot at max) with `K_OUT`
  and two per-path trims; the topology, the pot law and the loading are
  the circuit's. Without the trims the traced chain would put OCT 2 some
  6 dB below the manual's measurement.
* **C8 47n highpass.** The model passes the mixer through 47n into the
  base node, which gives ~90 Hz with the traced impedances. The direct
  path is therefore about −1.4 dB at 82 Hz and +2 dB above 300 Hz. If
  the real summing node is bootstrapped to the emitter the corner would
  be lower; the schematic does not settle it. It is a one-line change
  (`F_OUT_HP`) and the low end is the first thing to revisit by ear.
* **Anti-alias filter.** A 2nd-order 12 kHz lowpass sits in front of the
  multiplier so the switched signal's products do not fold in a 48 kHz
  model. The pedal switches the full-band signal; the 329/154 Hz output
  filters remove everything that the anti-alias filter removes, so it is
  inaudible.
* **Switching speed.** The JFET gate is driven through 1 M with ~10 pF,
  so the divider's gain transitions take a few microseconds; a 15 kHz
  one-pole models that. A hard switch would be an idealisation the
  hardware does not have.
* **Peak hold.** The 1 µF hold capacitors' discharge network is not fully
  legible in the scan; ~100 ms release and 5 % comparator hysteresis are
  estimates tuned to the pedal's documented behaviour (E1…E5 tracking,
  chord glitches), not measured values.
* **JFET on-resistance.** The 2SK30's channel resistance when on is
  taken as low enough to make the inverting gain the asymptotic −0.574;
  a few hundred ohms would move it by ~1 %.
* **Level convention.** 1.0 full scale = 1 V at the pedal input/output,
  as in the other Dataforte pedals; the op-amp rails (±3.5 V) and the
  output stage (±3.4 V) are soft limits.
* **No bypass circuit.** The pedal's JFET bypass is replaced by the
  plugin's 10 ms crossfade (the host bypass).

## Sources

* **BOSS OC-2 Service Notes**, May 10 1982, first edition — schematic,
  parts list, set-up/output table (the level and period measurements
  used by the tests).
* [hobby-hour.com OC-2 schematic][hh] — the widely copied redraw
  (Lehrberg/Sabro lineage) used to cross-check the topology.
* [Toshi's OC-2 MOD page][toshi] — a KiCad redraw of the same circuit
  that makes the FET-switched divider and the BA634 flip-flop explicit.
* **BOSS OC-2 Owner's Manual** (1997) — controls, the all-minimum =
  silence note, the "lower your guitar's tone for the low notes" advice.
* [Thermionic Studios OC-2 page][therm] — controls, buffered bypass,
  version history.
* diystompboxes.com, "Chopped Boss OC-2" (Ben Milner, 2007) and the
  follow-up threads — the divider analysis ("mangling the original
  signal into a sub octave, rather than mixing in a filtered square
  wave") and the practical tracking limits.
* [Champion Leccy, "The Rotund Robot"][rotund] — schematic walk-through
  of the tracking chain and the version differences.
* Architolk, "Boss OC-2 Octaver" — points to *Stompboxology: Frequency
  Division & Subharmonic Synthesis* (vol. 13 no. 3) for the divider
  principle.

## License

GPL-2.0-or-later. The Bitcount Grid Double font (used only to generate
the wordmark outline) is under the SIL Open Font License 1.1; its
licence ships in `plugins/Understudy/fonts/OFL.txt`.

[hh]: https://www.hobby-hour.com/electronics/s/oc2-octave.php
[toshi]: https://toshi.life.coocan.jp/review/diy_analog_octaver.html
[therm]: http://thermionic-studios.com/wiki/index.php?title=OC-2
[rotund]: https://championleccy.com/2018/01/01/project-2-the-rotund-robot-part-2-analysing-schematics
