Two octaves down, one octave down and direct, mixed by three pots that
load each other exactly as the passive mixer on the pedal does.

The octaves are not divided square waves. A 4013 flip-flop switches a 2SK30
JFET every second (and fourth) input cycle, so a differential amplifier flips
between +0.497 and −0.574 and the *boosted guitar signal itself* has its period
doubled. The waveform keeps the input's harmonic series — f/2, 3f/2, 5f/2 and
so on — which is why the OC-2 plays like a guitar instead of sounding like a
synth. A 329 Hz lowpass sits between the two dividers and a 154 Hz one after
the second.

## Tracking

The divider is monophonic, as the pedal is: a fundamental extractor with 723 Hz
and 717 Hz poles, a peak-held envelope with a ~100 ms release, and comparators
with 5% hysteresis clock the flip-flops. It tracks 41–659 Hz and glitches on
chords and inharmonic intervals — that mistracking is part of the sound, and
the test suite asserts it.

## Deviations

The scanned mixer and output gains are ambiguous, so the three paths are
trimmed to the service notes' set-up measurements (600 Hz: DIRECT +2.0 dB,
OCT 1 −1.0 dB, OCT 2 −4.5 dB). The tracking thresholds and the envelope release
are estimates. See the README.
