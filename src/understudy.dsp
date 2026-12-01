declare id "understudy";
declare name "Understudy";
declare category "Pitch";
declare author "Dataforte";
declare license "GPL-2.0-or-later";
declare description "Emulation of the 1982 BOSS OC-2 Octave: a JFET input buffer, a 4.7x boost stage, two CMOS flip-flop octave dividers that invert the boosted signal every second (and every fourth) input cycle through a switched differential amplifier, two lowpass filters, a three-pot passive mixer (OCT 2, DIRECT LEVEL, OCT 1) and an emitter-follower output. The dividers are driven by a full-wave rectifier, peak-hold and comparator tracking chain band-limited to the fundamental, so the pedal is monophonic and glitches on chords and low notes exactly as the original does.";

import("stdfaust.lib");

// ====================================================================
//  Circuit constants (BOSS OC-2 service notes, May 10 1982)
// ====================================================================

// Signal level: 1.0 full scale <-> 1 V at the pedal input and output, so
// the pedal's own gain structure is kept.

// --- Input buffer ---------------------------------------------------
// R1 10k + C1 22n into R3 1M (JFET gate), Q1 2SK30A source follower
// with R2 10k: 7.2 Hz highpass, gain ~0.95 (2SK30A-Y at Idss/2).
F_IN_HP  = 7.2;
G_BUFFER = 0.95;

// --- Boost stage (IC1) ----------------------------------------------
// Non-inverting: 1 + R7/(R6 + 1/(s C3)) with R7 10k, R6 2.7k,
// C3 10uF.  DC gain 1, AC gain 4.7 above 1/(2 pi R6 C3) = 5.9 Hz.
F_BOOST  = 5.9;

// --- Octave divider (IC5b / IC4b, identical stages) ------------------
// The flip-flop turns the 2SK30 (Q8/Q7) on and off.  The FET shunts the
// 100k leg (R49/R52) of the differential amplifier's + input divider
// (R45/R53 47k onto R49/R52 100k, feedback R43/R55 27k with R44/R54
// 47k into the - input):
//   FET off:  Av = (100/147)(1 + 27/47) - 27/47 = +0.497
//   FET on :  Av = -(27/47)                     = -0.574
// The asymmetry is what the pedal does: the two half cycles of the
// octave waveform have slightly different amplitudes.
G_DIV_OFF = 0.4970;
G_DIV_ON  = -0.5745;

// The 2SK30's channel resistance is not zero when on (a few hundred
// ohms), and the gate is driven through 1M with the FET's ~10pF input
// capacitance, so the switch edges take a few microseconds.  A one-pole
// at 15 kHz models that and softens the multiplier's edges.
F_SWITCH = 15e3;

// --- Octave lowpass filters -----------------------------------------
// LP1 (IC4a): R42 22k + C28 22n = 329 Hz.  R41 330k, R40 330k, C26
// 4.7n, C27 470p bootstrap the follower's input capacitance and do not
// change the response (the + input draws no current).
// LP2 (IC4b): R56 22k + C32 47n = 154 Hz, same bootstrap network.
F_LP1 = 329.0;
F_LP2 = 154.0;

// Anti-alias filter in front of the divider.  The pedal switches the
// full-bandwidth signal; in a 48 kHz model the products of the switch
// with the top of the guitar range would fold back.  Everything above
// a few kHz is removed by LP1/LP2 anyway, so a 2nd-order 12 kHz lowpass
// in front of the multiplier is inaudible and keeps the spectrum clean.
F_AA = 12e3;

// --- Tracking chain --------------------------------------------------
// R8 22k/C21 10n = 723 Hz into the U1D follower, then R10 33k/C20 330p
// (21 kHz) and R32 33k/C18 10n with R31 68k: a 717 Hz pole (33k||68k
// into 10n) with 0.67 DC gain.  That is the "fundamental extractor": the
// comparators see a signal band-limited to roughly 700 Hz, which is why
// the pedal tracks low notes well and chords badly.
F_TRK1 = 723.0;
F_TRK2 = 717.0;
G_TRK  = 0.67;

// Peak hold: the precision rectifiers (U2A/U2D with 1N914s) charge
// C22/C23 1uF through 1k and discharge through ~100k (estimate from the
// surrounding network).  Time constant ~100 ms at 48 kHz.
F_ENV_REL = 0.99979;                // exp(-1/(0.1*48000))
// Comparator hysteresis as a fraction of the peak-held envelope: the
// comparators' reference is derived from the rectified peak, so the
// threshold scales with the note and the square stays ~50% duty.
ENV_HYST  = 0.05;
// Below this envelope the tracker stops toggling (the pedal's noise
// floor); the flip-flops then hold their state.
ENV_FLOOR = 1e-4;

// --- Mixer -----------------------------------------------------------
// Three 100k B (linear) pots: signal at the top, +4V (AC ground) at the
// bottom, wiper through a 100k resistor into Q2's base, which R20 1M
// holds at bias.  The other pots load the summing node, so turning one
// up ducks the others - part of the pedal's feel.
R_POT    = 100e3;
R_SUM    = 100e3;
R_BASE   = 1e6;
// C8 47n into the ~37k summing node = ~90 Hz; the direct path is
// noticeably thin below that, and OCT 2 on a low E loses its bottom.
F_OUT_HP = 90.0;
// Emitter follower Q2 (R15 10k): gain 0.98.
G_OUT    = 0.98;

// --- Level calibration (service-notes set-up table) ------------------
// The scan does not resolve the summing network's real gain, so the
// path levels follow the service notes' measured set-up table instead
// (600 Hz sine, one pot at maximum, the others at minimum):
//   DIRECT LEVEL  +2.0 dB
//   OCT 1         -1.0 dB
//   OCT 2         -4.5 dB
// K_OUT is the output stage's net gain; K_OCT1 / K_OCT2 trim the two
// octave paths so the three measurements are reproduced exactly.
K_OUT   = 4.24;
K_OCT1  = 0.680;
K_OCT2  = 2.37;

// Op-amp / output headroom: the TL022 runs from 9 V with a 4.5 V bias,
// so it swings about +/-3.5 V; Q2 saturates near +/-3.4 V.
V_RAIL  = 3.5;
V_OUT   = 3.4;

// ====================================================================
//  Controls
// ====================================================================
// Pot positions 0..10 (fraction of clockwise travel, 7 o'clock..5
// o'clock), all three 100kB linear as on the pedal.  Defaults: the
// classic octave setting (OCT 1 up, direct just under it).
oct2   = hslider("oct2[name:OCT 2]", 0.0, 0.0, 10.0, 0.01) : si.smooth(0.999);
direct = hslider("direct[name:DIRECT]", 7.0, 0.0, 10.0, 0.01) : si.smooth(0.999);
oct1   = hslider("oct1[name:OCT 1]", 6.0, 0.0, 10.0, 0.01) : si.smooth(0.999);

pd = direct/10.0;
p1 = oct1/10.0;
p2 = oct2/10.0;

// ====================================================================
//  Audio path
// ====================================================================

// Input buffer: R1/C1/R3 7.2 Hz highpass, Q1 source follower.
buf = fi.highpass(1, F_IN_HP) : *(G_BUFFER);

// Boost stage: unity at DC, 4.7x above 5.9 Hz, then the op-amp rails.
boost(x) = (x + 3.7*(x : fi.highpass(1, F_BOOST))) : (*(1.0/V_RAIL) : ma.tanh : *(V_RAIL));

// A flip-flop square smoothed to the FET's finite switching time: the
// differential amplifier's gain swings between G_DIV_OFF and G_DIV_ON.
gate(s, x) = x * (G_DIV_OFF + (G_DIV_ON - G_DIV_OFF)*(s : fi.lowpass(1, F_SWITCH)));

// Anti-alias lowpass in front of the divider.
aafilt = fi.lowpass(2, F_AA);

// ====================================================================
//  Tracker: full-wave rectifier + peak hold, comparator, two dividers
// ====================================================================
// State: (comparator, flip-flop 1, flip-flop 2).  Each rising edge of
// the comparator toggles FF1 (f/2 -> OCT 1); every second edge toggles
// FF2 (f/4 -> OCT 2), exactly as the 4013s do.  The comparator's
// threshold is tied to the peak-held rectified level (the OC-2's
// "peak hold" trick), which keeps the duty cycle near 50% and makes
// low notes and chords mistrack the way the pedal does.
step(prev, f1, f2, x) = (sq, f1n, f2n, s1, s2)
with {
    env  = x : (envlp ~ _) with { envlp(pre, xx) = max(abs(xx), pre*F_ENV_REL); };
    th   = max(ENV_HYST*env, ENV_FLOOR);
    sq   = select2(x > th, select2(x < 0.0 - th, 0.0, prev), 1.0);
    rise = sq*(1.0 - prev);
    f1n  = select2(rise > 0.5, f1, 1.0 - f1);
    f2n  = select2(rise*f1 > 0.5, f2, 1.0 - f2);
    s1   = select2(f1n > 0.5, 0.0, 1.0);
    s2   = select2(f2n > 0.5, 0.0, 1.0);
};

// two 0/1 switch states (1 = FET on, inverting)
track = step ~ (_,_,_) : (!,!,!,_,_);

// fundamental extractor ahead of the comparators
pre_trk = fi.lowpass(1, F_TRK1) : fi.lowpass(1, F_TRK2) : *(G_TRK);

// ====================================================================
//  Mixer
// ====================================================================
// Each pot: wiper at p*V with the Thevenin resistance p(1-p)R_pot in
// series with R59/R60/R61 100k; node = sum into R20 1M.
branch_gain(p) = 1.0/(R_SUM + R_POT*p*(1.0 - p));

mixer(vd, v1, v2) = (vd*(pd*branch_gain(pd)) + v1*(p1*branch_gain(p1)) + v2*(p2*branch_gain(p2)))
                    / (1.0/R_BASE + branch_gain(pd) + branch_gain(p1) + branch_gain(p2));

// ====================================================================
//  Process
// ====================================================================
process = _ : buf : split
with {
    split(d) = octave(d, boost(d));

    octave(dry, b) = mixer(dry, K_OCT1*o1, K_OCT2*o2) * K_OUT : out_stage
    with {
        sw = pre_trk(b) : track;            // (s1, s2)
        s1 = sw : _,! ;                     // first switch (f/2)
        s2 = sw : !,_ ;                     // second switch (f/4)
        d1 = aafilt(b) : gate(s1);              // divider 1 (f/2)
        o1 = d1 : fi.lowpass(1, F_LP1);     // OCT 1 signal
        d2 = o1 : gate(s2);                 // divider 2 (f/4), fed from OCT 1
        o2 = d2 : fi.lowpass(1, F_LP2);     // OCT 2 signal
    };
};

// C8 47n highpass, Q2 emitter follower, then the output headroom.
out_stage = fi.highpass(1, F_OUT_HP) : *(G_OUT) : (*(1.0/V_OUT) : ma.tanh : *(V_OUT));
