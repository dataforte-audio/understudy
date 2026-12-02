/*
 * Understudy - LV2 test harness
 *
 * Loads the plugin with the raw LV2 C API, exercises the DSP with a few
 * control/audio scenarios and checks the results against the measured
 * behaviour of the BOSS OC-2 that the model encodes:
 *   - the service notes' set-up table: DIRECT +2 dB, OCT 1 -1 dB,
 *     OCT 2 -4.5 dB at 600 Hz with one pot at maximum;
 *   - the octave is the input waveform with its period doubled (the
 *     fundamental at f/2 plus the 3f/2 component, little f),
 *     not a synthetic square wave;
 *   - the pots are linear and load each other (passive mixer);
 *   - the tracker divides 41 Hz..660 Hz and mistracks on chords;
 *   - the direct path's C8 47n highpass cuts below ~90 Hz;
 *   - bypass, silence, sample rates, random controls.
 *
 * Usage: ./us_test /path/to/understudy.lv2/understudy_dsp.so
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <dlfcn.h>

#include "lv2host.h"

typedef struct _LV2_Descriptor LV2_Descriptor;
typedef void *LV2_Handle;

struct _LV2_Descriptor {
  const char *plugin_uri;
  LV2_Handle (*instantiate)(const LV2_Descriptor *, double, const char *,
                            const void *const *);
  void (*connect_port)(LV2_Handle, unsigned int, void *);
  void (*activate)(LV2_Handle);
  void (*run)(LV2_Handle, unsigned int);
  void (*deactivate)(LV2_Handle);
  void (*cleanup)(LV2_Handle);
  void *reserved;
};

/* DPF port layout: audio in/out, three pots, lv2:enabled */
enum { OCT2, DIRECT, OCT1, NCTRL };
#define P_IN      0
#define P_OUT     1
#define P_CTRL0   2
#define P_ENABLED 5

#define BLOCK 2048

static int failures = 0;
static const LV2_Descriptor *desc;
static float ctrl[NCTRL];
static float enabled = 1.0f;
static float in[BLOCK], out[BLOCK];

static void
check(int ok, const char *msg)
{
  printf("%s: %s\n", ok ? "PASS" : "FAIL", msg);
  if (!ok)
    ++failures;
}

static void
pots(double oct2, double direct, double oct1)
{
  ctrl[OCT2] = (float)oct2;
  ctrl[DIRECT] = (float)direct;
  ctrl[OCT1] = (float)oct1;
}

static LV2_Handle
open_plugin(double sr)
{
  LV2_Handle h = desc->instantiate(desc, sr, NULL,
                                   (const void *const *)host_get_features(BLOCK));
  if (!h)
    return NULL;
  for (int i = 0; i < NCTRL; ++i)
    desc->connect_port(h, P_CTRL0 + i, &ctrl[i]);
  enabled = 1.0f;
  desc->connect_port(h, P_ENABLED, &enabled);
  desc->connect_port(h, P_OUT, out);
  desc->connect_port(h, P_IN, in);
  desc->activate(h);
  return h;
}

static void
close_plugin(LV2_Handle h)
{
  desc->deactivate(h);
  desc->cleanup(h);
}

/* Render `total` samples of `sig` through `h` in fixed BLOCK chunks
   (pat == NULL) or in the repeating block-size pattern `pat`. A host may
   run in freewheeling/offline mode and pick any block size, so the output
   must not depend on the chunking. */
static void
render_blockpattern(LV2_Handle h, const float *sig, float *dst, int total,
                    const int *pat, int npat)
{
  int pos = 0, k = 0;
  while (pos < total) {
    int n = pat ? pat[k++ % npat] : BLOCK;
    if (n > total - pos)
      n = total - pos;
    memcpy(in, sig + pos, (size_t)n * sizeof(float));
    desc->run(h, (uint32_t)n);
    memcpy(dst + pos, out, (size_t)n * sizeof(float));
    pos += n;
  }
}

static double
db(double x)
{
  return 20.0 * log10(x + 1e-30);
}

static double
rms_of(const float *x, int n)
{
  double a = 0;
  for (int i = 0; i < n; ++i)
    a += (double)x[i] * x[i];
  return sqrt(a / n);
}

/* Run a continuous-phase sine for `secs`; return the output rms over the
   last `tail` blocks (tail=1: the last block). *finite reports NaN/Inf. */
static double
sine_rms(LV2_Handle h, double sr, double freq, double amp, double secs,
         int tail, int *finite)
{
  static long phase = 0;
  int nblocks = (int)(secs * sr / BLOCK) + 1;
  double acc = 0;
  int n = 0;
  if (tail < 1)
    tail = 1;
  *finite = 1;
  for (int b = 0; b < nblocks; ++b) {
    for (int i = 0; i < BLOCK; ++i, ++phase)
      in[i] = (float)(amp * sin(2.0 * M_PI * freq * phase / sr));
    desc->run(h, BLOCK);
    if (b >= nblocks - tail) {
      for (int i = 0; i < BLOCK; ++i) {
        if (!isfinite(out[i]))
          *finite = 0;
        acc += (double)out[i] * out[i];
      }
      n += BLOCK;
    }
  }
  return sqrt(acc / n);
}

/* Capture the last `nblk` output blocks of a continuous-phase sine. */
static int
capture(LV2_Handle h, double sr, double freq, double amp, double secs,
        int nblk, float *buf)
{
  static long phase = 0;
  const int nblocks = (int)(secs * sr / BLOCK) + 1;
  const int n = nblk * BLOCK;
  int have = 0;
  for (int b = 0; b < nblocks; ++b) {
    for (int i = 0; i < BLOCK; ++i, ++phase)
      in[i] = (float)(amp * sin(2.0 * M_PI * freq * phase / sr));
    desc->run(h, BLOCK);
    if (b >= nblocks - nblk) {
      memcpy(buf + have, out, sizeof(float) * BLOCK);
      have += BLOCK;
    }
  }
  return have < n ? have : n;
}

/* Amplitude of `freq` in a captured block (Hann window, coherent gain
   corrected): returns the sine amplitude, so a full-scale sine reads 1. */
static double
amp_at(const float *x, int n, double sr, double freq)
{
  double re = 0, im = 0, sw = 0;
  for (int i = 0; i < n; ++i) {
    const double w = 0.5 - 0.5 * cos(2.0 * M_PI * i / (n - 1));
    const double ph = 2.0 * M_PI * freq * i / sr;
    re += w * x[i] * cos(ph);
    im += w * x[i] * sin(ph);
    sw += w;
  }
  return 2.0 * sqrt(re * re + im * im) / sw;
}

/* Period of the captured signal from its autocorrelation (samples), or 0. */
static double
period_of(const float *x, int n, double minlag, double maxlag)
{
  double best = 0;
  int bl = 0;
  const int lo = (int)minlag, hi = (int)maxlag;
  double e0 = 0;
  for (int i = 0; i < n; ++i)
    e0 += (double)x[i] * x[i];
  if (e0 <= 0)
    return 0;
  for (int lag = lo; lag <= hi && lag < n; ++lag) {
    double s = 0;
    for (int i = 0; i + lag < n; ++i)
      s += (double)x[i] * x[i + lag];
    const double r = s / e0;
    if (r > best) { best = r; bl = lag; }
  }
  return bl;
}

static void
advance(LV2_Handle h, long samples)
{
  while (samples > 0) {
    int n = samples > BLOCK ? BLOCK : (int)samples;
    memset(in, 0, sizeof(float) * n);
    desc->run(h, n);
    samples -= n;
  }
}

/* positive-going zero crossings per second in the last `secs` of a sine */
static double
rise_rate(LV2_Handle h, double sr, double freq, double amp, double secs)
{
  static long phase = 0;
  const int nblocks = (int)(secs * sr / BLOCK);
  int rises = 0;
  float prev = 0;
  for (int b = 0; b < nblocks; ++b) {
    for (int i = 0; i < BLOCK; ++i, ++phase)
      in[i] = (float)(amp * sin(2.0 * M_PI * freq * phase / sr));
    desc->run(h, BLOCK);
    if (b >= 2) {
      for (int i = 0; i < BLOCK; ++i) {
        if (prev < 0.0f && out[i] >= 0.0f)
          ++rises;
        prev = out[i];
      }
    }
  }
  return rises / (secs * (nblocks - 2) / nblocks);
}

int
main(int argc, char **argv)
{
  if (argc < 2) {
    fprintf(stderr, "usage: %s plugin.so\n", argv[0]);
    return 1;
  }
  void *lib = dlopen(argv[1], RTLD_NOW);
  if (!lib) {
    fprintf(stderr, "cannot dlopen %s: %s\n", argv[1], dlerror());
    return 1;
  }
  const LV2_Descriptor *(*desc_fn)(unsigned int) =
    (const LV2_Descriptor * (*)(unsigned int)) dlsym(lib, "lv2_descriptor");
  desc = desc_fn ? desc_fn(0) : NULL;
  check(desc != NULL && desc->plugin_uri != NULL, "lv2_descriptor(0)");
  if (!desc)
    return 1;

  const double SR = 48000;
  int fin;
  double r, r1, r2;
  char msg[240];

  pots(0, 7, 6);
  LV2_Handle h = open_plugin(SR);
  check(h != NULL, "instantiate @48k");
  if (!h)
    return 1;

  /* --- bypass (lv2_enabled = 0) must be exact dry ------------------ */
  enabled = 0.0f;
  sine_rms(h, SR, 1000, 0.5, 0.5, 1, &fin);
  double maxdiff = 0;
  for (int i = 0; i < BLOCK; ++i)
    maxdiff = fmax(maxdiff, fabs((double)out[i] - in[i]));
  check(maxdiff < 1e-6, "bypassed: output == input (exact dry)");
  enabled = 1.0f;

  /* --- service-notes set-up table (600 Hz, one pot at max) ---------- */
  {
    pots(0, 10, 0);
    r = sine_rms(h, SR, 600, 0.1, 2.0, 2, &fin);
    snprintf(msg, sizeof msg, "DIRECT max: %+.2f dB (service notes +2.0)", db(r / 0.07071));
    check(fin && fabs(db(r / 0.07071) - 2.0) < 0.7, msg);

    pots(0, 0, 10);
    r = sine_rms(h, SR, 600, 0.1, 2.0, 2, &fin);
    snprintf(msg, sizeof msg, "OCT 1 max: %+.2f dB (service notes -1.0)", db(r / 0.07071));
    check(fin && fabs(db(r / 0.07071) + 1.0) < 1.0, msg);

    pots(10, 0, 0);
    r = sine_rms(h, SR, 600, 0.1, 2.0, 2, &fin);
    snprintf(msg, sizeof msg, "OCT 2 max: %+.2f dB (service notes -4.5)", db(r / 0.07071));
    check(fin && fabs(db(r / 0.07071) + 4.5) < 1.0, msg);
  }

  /* --- the octave is the input waveform at half the frequency ------ */
  {
    static float cap[16 * BLOCK];
    pots(0, 0, 10);
    int n = capture(h, SR, 220, 0.1, 2.0, 16, cap);
    const double a1 = amp_at(cap, n, SR, 110);
    const double a2 = amp_at(cap, n, SR, 330);
    const double a3 = amp_at(cap, n, SR, 220);
    snprintf(msg, sizeof msg,
             "220 Hz in: octave 110 Hz %+.1f dB, 3f/2 330 Hz %+.1f dB, "
             "leftover 220 Hz %+.1f dB",
             db(a1 / 0.1), db(a2 / 0.1), db(a3 / 0.1));
    /* the asymmetric switch (+0.497/-0.574) and its finite edges leave a
       little of the original note in the octave: -18 dB here, on purpose */
    check(a1 > 0.02 && a2 > 0.015 && db(a3 / (a1 + 1e-30)) < -15.0, msg);

    /* the waveform's period is exactly doubled (autocorrelation) */
    const double p = period_of(cap, n, SR / 160.0, SR / 40.0);
    snprintf(msg, sizeof msg, "220 Hz in: octave period %.2f ms (expect %.2f ms)",
             1e3 * p / SR, 1e3 * 2.0 / 220.0);
    check(fabs(p - 2.0 * SR / 220.0) < 0.05 * 2.0 * SR / 220.0, msg);

    /* a 440 Hz input must give 220 Hz */
    pots(0, 0, 10);
    n = capture(h, SR, 440, 0.1, 2.0, 16, cap);
    const double b1 = amp_at(cap, n, SR, 220);
    const double b2 = amp_at(cap, n, SR, 440);
    snprintf(msg, sizeof msg, "440 Hz in: octave at 220 Hz %+.1f dB, 440 Hz %+.1f dB",
             db(b1 / 0.1), db(b2 / 0.1));
    check(b1 > 0.02 && db(b2 / (b1 + 1e-30)) < -15.0, msg);
  }

  /* --- tracking: 41..659 Hz divide by two --------------------------- */
  {
    static float cap[16 * BLOCK];
    const double notes[] = { 41.2, 55.0, 82.4, 110.0, 146.8, 196.0, 246.9, 329.6, 440.0, 659.3 };
    int ok = 1;
    pots(0, 0, 10);
    for (int i = 0; i < 10; ++i) {
      int n = capture(h, SR, notes[i], 0.15, 2.0, 16, cap);
      const double want = 2.0 * SR / notes[i];
      const double p = period_of(cap, n, 0.8 * want, 1.25 * want);
      const double half = amp_at(cap, n, SR, notes[i] / 2.0);
      const double fund = amp_at(cap, n, SR, notes[i]);
      if (fabs(p - want) > 0.06 * want || half < 0.01 || fund > half) {
        ok = 0;
        printf("      %6.1f Hz -> period %.2f ms (expect %.2f ms), f/2 %.3f, f %.3f\n",
               notes[i], 1e3 * p / SR, 1e3 * want / SR, half, fund);
      }
    }
    check(ok, "tracking 41..659 Hz: octave period doubled for every note");
  }

  /* --- chords mistrack (the OC-2's glitch) -------------------------- */
  {
    static float cap[16 * BLOCK];
    /* measure the best normalized autocorrelation over the octave range:
       a clean division is periodic (~1.0), a chord's is not */
    struct { double ac; int lag; } best = { -2.0, 0 };
    pots(0, 0, 10);
    int n = capture(h, SR, 110.0, 0.15, 2.0, 16, cap);
    for (int lag = (int)(0.012 * SR); lag < (int)(0.030 * SR); ++lag) {
      double s = 0, ea = 0, eb = 0;
      for (int i = 0; i + lag < n; ++i) {
        s += (double)cap[i] * cap[i + lag];
        ea += (double)cap[i] * cap[i];
        eb += (double)cap[i + lag] * cap[i + lag];
      }
      const double r = s / sqrt(ea * eb);
      if (r > best.ac) { best.ac = r; best.lag = lag; }
    }
    const double mono_ac = best.ac;
    /* a minor third (110 + 233 Hz) is inharmonic for the divider: the
       zero crossings wander and the octave wobbles */
    static long phase2 = 0;
    const int nblocks = (int)(2.0 * SR / BLOCK);
    int have = 0;
    for (int b = 0; b < nblocks; ++b) {
      for (int i = 0; i < BLOCK; ++i, ++phase2)
        in[i] = (float)(0.1 * sin(2.0 * M_PI * 110.0 * phase2 / SR) +
                        0.1 * sin(2.0 * M_PI * 233.0 * phase2 / SR));
      desc->run(h, BLOCK);
      if (b >= nblocks - 16) {
        memcpy(cap + have, out, sizeof(float) * BLOCK);
        have += BLOCK;
      }
    }
    best.ac = -2.0;
    for (int lag = (int)(0.012 * SR); lag < (int)(0.030 * SR); ++lag) {
      double s = 0, ea = 0, eb = 0;
      for (int i = 0; i + lag < have; ++i) {
        s += (double)cap[i] * cap[i + lag];
        ea += (double)cap[i] * cap[i];
        eb += (double)cap[i + lag] * cap[i + lag];
      }
      const double r = s / sqrt(ea * eb);
      if (r > best.ac) best.ac = r;
    }
    snprintf(msg, sizeof msg,
             "mono 110 Hz: octave autocorrelation %.2f; chord 110+233 Hz: %.2f "
             "(glitches - not a clean division)", mono_ac, best.ac);
    check(mono_ac > 0.95 && best.ac < 0.85, msg);
  }

  /* --- linear pots and passive-mixer loading ----------------------- */
  {
    pots(0, 10, 0);
    r1 = sine_rms(h, SR, 600, 0.05, 1.5, 2, &fin);
    pots(0, 5, 0);
    r2 = sine_rms(h, SR, 600, 0.05, 1.5, 2, &fin);
    snprintf(msg, sizeof msg, "DIRECT 5 is %.2f dB below 10 (linear pot)",
             db(r1 / r2));
    check(fin && fabs(db(r1 / r2) - 6.02) < 1.5, msg);

    pots(0, 5, 5);
    const double r12 = sine_rms(h, SR, 600, 0.05, 1.5, 2, &fin);
    snprintf(msg, sizeof msg,
             "two paths at 5 sum to %.2f dB over one at 5 (loading; expect < 6 dB)",
             db(r12 / r2));
    check(fin && db(r12 / r2) < 6.0 && db(r12 / r2) > 1.0, msg);
  }

  /* --- all pots at minimum: silence (the manual says so) ----------- */
  {
    pots(0, 0, 0);
    r = sine_rms(h, SR, 600, 0.5, 1.0, 1, &fin);
    snprintf(msg, sizeof msg, "all pots at minimum: output rms %.2e (silence)", r);
    check(fin && r < 1e-5, msg);
  }

  /* --- direct path's C8 47n highpass ------------------------------- */
  {
    pots(0, 10, 0);
    const double lo = sine_rms(h, SR, 82, 0.1, 1.5, 2, &fin);
    const double mid = sine_rms(h, SR, 1000, 0.1, 1.5, 2, &fin);
    snprintf(msg, sizeof msg,
             "DIRECT response: 82 Hz %+.1f dB, 1 kHz %+.1f dB (C8 47n highpass)",
             db(lo / 0.07071), db(mid / 0.07071));
    check(fin && db(mid / 0.07071) > 1.5 && db(lo / 0.07071) < -0.5,
          msg);
  }

  /* --- both octaves together keep their own periods ---------------- */
  {
    static float cap[16 * BLOCK];
    pots(10, 0, 10);
    int n = capture(h, SR, 600, 0.1, 2.0, 16, cap);
    const double o1 = amp_at(cap, n, SR, 300);
    const double o2 = amp_at(cap, n, SR, 150);
    snprintf(msg, sizeof msg,
             "600 Hz in, OCT 1 + OCT 2: 300 Hz %+.1f dB, 150 Hz %+.1f dB",
             db(o1 / 0.1), db(o2 / 0.1));
    check(o1 > 0.02 && o2 > 0.01, msg);
  }

  /* --- bypass crossfade (lv2:enabled): click-free, back to dry ------ */
  {
    long ph = 0;
    double wetstep = 0, drystep = 0, fadestep = 0, prev = 0;
    pots(0, 7, 6);
    enabled = 1.0f;
    for (int b = 0; b < 48; ++b) {
      for (int i = 0; i < BLOCK; ++i, ++ph)
        in[i] = (float)(0.5 * sin(2.0 * M_PI * 220.0 * ph / SR));
      desc->run(h, BLOCK);
      for (int i = 0; i < BLOCK; ++i) {
        if (b == 47 && i > 0)
          wetstep = fmax(wetstep, fabs(out[i] - out[i - 1]));
        if (i > 0)
          drystep = fmax(drystep, fabs(in[i] - in[i - 1]));
      }
      prev = out[BLOCK - 1];
    }
    enabled = 0.0f;
    for (int b = 0; b < 4; ++b) {
      for (int i = 0; i < BLOCK; ++i, ++ph)
        in[i] = (float)(0.5 * sin(2.0 * M_PI * 220.0 * ph / SR));
      desc->run(h, BLOCK);
      for (int i = 0; i < BLOCK; ++i) {
        if (b < 2)
          fadestep = fmax(fadestep, fabs(out[i] - prev));
        prev = out[i];
      }
    }
    snprintf(msg, sizeof msg,
             "bypass fade: max step %.4f (wet %.4f, dry %.4f): no click",
             fadestep, wetstep, drystep);
    check(fadestep <= 1.2 * fmax(wetstep, drystep), msg);
    advance(h, BLOCK);
    maxdiff = 0;
    for (int i = 0; i < BLOCK; ++i)
      maxdiff = fmax(maxdiff, fabs((double)out[i] - in[i]));
    check(maxdiff < 1e-6, "bypassed again: output == input after the 10 ms fade");
    enabled = 1.0f;
  }

  /* --- silence in, silence out ------------------------------------- */
  {
    memset(in, 0, sizeof(float) * BLOCK);
    for (int b = 0; b < 40; ++b)
      desc->run(h, BLOCK);
    double m = 0;
    for (int i = 0; i < BLOCK; ++i)
      m = fmax(m, fabs(out[i]));
    check(m < 1e-5, "silence in: silence out");
  }

  /* --- long run with random controls and noise ---------------------- */
  int stable = 1;
  srand(1);
  for (int b = 0; b < 4096 && stable; ++b) {
    if (b % 16 == 0) {
      ctrl[OCT2] = rand() % 101 / 10.0f;
      ctrl[DIRECT] = rand() % 101 / 10.0f;
      ctrl[OCT1] = rand() % 101 / 10.0f;
    }
    for (int i = 0; i < BLOCK; ++i)
      in[i] = (rand() % 2001 / 1000.0f - 1.0f) * 0.8f;
    desc->run(h, BLOCK);
    for (int i = 0; i < BLOCK; ++i)
      if (!isfinite(out[i]) || fabsf(out[i]) > 4.0f)
        stable = 0;
  }
  check(stable, "4096 blocks noise + random controls: finite, bounded");
  close_plugin(h);

  /* --- other sample rates ------------------------------------------- */
  const double rates[] = { 44100, 88200, 96000, 192000 };
  for (int i = 0; i < 4; ++i) {
    pots(0, 7, 6);
    LV2_Handle h2 = open_plugin(rates[i]);
    r = h2 ? sine_rms(h2, rates[i], 220, 0.2, 1.5, 2, &fin) : -1;
    snprintf(msg, sizeof msg, "@%.0f Hz: finite, sensible level (rms %.3f)",
             rates[i], r);
    check(h2 && fin && r > 0.01 && r < 4.0, msg);
    if (h2)
      close_plugin(h2);
  }

  /* ---- freewheeling: block size must not change the output ----------- */
  {
    static float sig[4096], fixed[4096], patched[4096];
    const int pat[] = { 1, 3, 7, 33, 2, BLOCK - 1, 5, BLOCK / 2 };
    char msg[160];
    for (int i = 0; i < 4096; ++i)
      sig[i] = (i == 0) ? 0.5f : (i == 700) ? -0.25f : 0.0f;
    pots(5.0, 5.0, 5.0);
    LV2_Handle ha = open_plugin(48000.0);
    render_blockpattern(ha, sig, fixed, 4096, NULL, 0);
    close_plugin(ha);
    pots(5.0, 5.0, 5.0);
    LV2_Handle hb = open_plugin(48000.0);
    render_blockpattern(hb, sig, patched, 4096, pat,
                        (int)(sizeof pat / sizeof pat[0]));
    close_plugin(hb);
    double maxdiff = 0.0;
    for (int i = 0; i < 4096; ++i) {
      double d = fabs(fixed[i] - patched[i]);
      if (d > maxdiff)
        maxdiff = d;
    }
    snprintf(msg, sizeof msg,
             "block size 1..%d does not change the output (maxdiff %.1e)",
             BLOCK, maxdiff);
    check(ha && hb && maxdiff < 1e-6, msg);
  }

  dlclose(lib);
  printf("\n%s (%d failure%s)\n", failures ? "TESTS FAILED" : "ALL TESTS PASSED",
         failures, failures == 1 ? "" : "s");
  return failures ? 1 : 0;
}
