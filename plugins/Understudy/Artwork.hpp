/*
 * Understudy - pedal artwork, drawn with cairo.
 *
 * Shared by the scalable plugin UI (UIUnderstudy.cpp) and by the modgui
 * renderer (tools/render_modgui.cpp), so the desktop GUI and the modgui
 * look the same. Everything is drawn in a fixed design space of W x H
 * units; callers scale the cairo context.
 *
 * The layout recalls the 1982 octaver: a dark metal-flake brown compact
 * enclosure, cream silkscreen, the two large OCT 2 / OCT 1 knobs flanking
 * a small DIRECT LEVEL knob under the CHECK lamp, and the footswitch on
 * the bare enclosure below. The paint, lettering and branding are our own.
 *
 * Copyright (C) 2026 Dataforte
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <cairo.h>
#include <cmath>
#include <cstring>

#include "BrandPath.hpp"

namespace us_art {

constexpr double W = 285.0;
constexpr double H = 440.0;

// ---- palette ---------------------------------------------------------
struct RGB { double r, g, b; };
constexpr RGB kBodyTop     { 0.310, 0.212, 0.150 };   // metal-flake brown, lit
constexpr RGB kBodyBottom  { 0.145, 0.093, 0.062 };
constexpr RGB kFaceTop     { 0.262, 0.176, 0.122 };   // face plate
constexpr RGB kFaceBottom  { 0.176, 0.113, 0.076 };
constexpr RGB kInk         { 0.945, 0.902, 0.800 };   // cream silkscreen
constexpr RGB kSoft        { 0.780, 0.700, 0.560 };
constexpr RGB kCopper      { 0.898, 0.545, 0.243 };   // accent rule
constexpr RGB kEtch        { 0.070, 0.045, 0.030 };   // engraved shadow

// ---- control layout --------------------------------------------------
enum Kind { kKnob, kSelector, kToggle, kFootswitch };

struct Control {
    int    param;      // DPF parameter index
    Kind   kind;
    double x, y;       // centre
    double r;          // hit radius (knobs, selectors, footswitch)
    double w, h;       // hit box (toggles), centred on x, y
    double min, max;
};

// parameter indices (mirrors DistrhoPluginInfo.h)
enum { P_OCT2, P_DIRECT, P_OCT1, P_BYPASS, P_COUNT };

// Positions are snapped so that every modgui element (centre minus half
// its film box) lands on a whole CSS pixel (1.25 design units): browsers
// place backgrounds at fractional offsets with sub-pixel blur otherwise.
// tools/render_modgui.cpp refuses to generate fractional positions.
constexpr double KNOB_Y = 105.0, KNOB_R = 26.0;
constexpr double KX[2] = { 77.5, 207.5 };           // OCT 2, OCT 1
constexpr double DIR_X = 142.5, DIR_Y = 117.5, DIR_R = 14.0;
constexpr double LED_X = 142.5, LED_Y = 45.0;
constexpr double FOOT_X = 142.5, FOOT_Y = 375.0;

constexpr Control kControls[] = {
    { P_OCT2,   kKnob,       KX[0],  KNOB_Y, KNOB_R, 0,    0,  0, 10 },
    { P_OCT1,   kKnob,       KX[1],  KNOB_Y, KNOB_R, 0,    0,  0, 10 },
    { P_DIRECT, kKnob,       DIR_X,  DIR_Y,  DIR_R,  0,    0,  0, 10 },
    { P_BYPASS, kFootswitch, FOOT_X, FOOT_Y, 24.0,   0,    0,  0, 1 },
};
constexpr int kNumControls = sizeof(kControls) / sizeof(kControls[0]);

struct State {
    float value[P_COUNT] = { 0.0f, 7.0f, 6.0f, 0.0f };
};

// ---- helpers ---------------------------------------------------------
inline void set(cairo_t* cr, const RGB& c, double a = 1.0)
{
    cairo_set_source_rgba(cr, c.r, c.g, c.b, a);
}

inline void rounded_rect(cairo_t* cr, double x, double y, double w, double h,
                         double rtl, double rtr, double rbr, double rbl)
{
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - rtr, y + rtr, rtr, -M_PI / 2, 0);
    cairo_arc(cr, x + w - rbr, y + h - rbr, rbr, 0, M_PI / 2);
    cairo_arc(cr, x + rbl, y + h - rbl, rbl, M_PI / 2, M_PI);
    cairo_arc(cr, x + rtl, y + rtl, rtl, M_PI, 3 * M_PI / 2);
    cairo_close_path(cr);
}

enum Align { kLeft, kCenter, kRight };

// Draw text with its baseline at y. If maxw > 0 the text is squeezed
// horizontally to fit; if fitw > 0 it is stretched/squeezed to exactly fitw.
inline void text(cairo_t* cr, const char* s, double x, double y, double size,
                 const RGB& c, Align align = kCenter, bool bold = true,
                 const char* family = "DejaVu Sans Condensed",
                 double maxw = 0.0, double fitw = 0.0,
                 cairo_font_slant_t slant = CAIRO_FONT_SLANT_NORMAL,
                 double spacing = 0.0)
{
    cairo_save(cr);
    cairo_select_font_face(cr, family, slant,
                           bold ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, size);
    cairo_text_extents_t e;
    cairo_text_extents(cr, s, &e);
    double sx = 1.0;
    if (fitw > 0.0 && e.x_advance > 0.0)
        sx = fitw / e.x_advance;
    else if (maxw > 0.0 && e.x_advance > maxw)
        sx = maxw / e.x_advance;
    const double w = (e.x_advance + spacing * (double)strlen(s)) * sx;
    double x0 = x;
    if (align == kCenter) x0 = x - w / 2;
    else if (align == kRight) x0 = x - w;
    cairo_translate(cr, x0, y);
    cairo_scale(cr, sx, 1.0);
    cairo_move_to(cr, 0, 0);
    set(cr, c);
    if (spacing != 0.0) {
        double cx = 0;
        for (const char* p = s; *p; ++p) {
            char b[2] = { *p, 0 };
            cairo_move_to(cr, cx, 0);
            cairo_show_text(cr, b);
            cairo_text_extents_t ce;
            cairo_text_extents(cr, b, &ce);
            cx += ce.x_advance + spacing;
        }
    } else {
        cairo_show_text(cr, s);
    }
    cairo_restore(cr);
    cairo_new_path(cr);
}

// Silkscreen lettering with a shallow engraved shadow underneath.
inline void printed(cairo_t* cr, const char* s, double x, double y, double size,
                    Align align = kCenter, const char* family = "DejaVu Sans Condensed",
                    double maxw = 0.0, double spacing = 0.0, bool bold = true)
{
    text(cr, s, x + 0.7, y + 0.7, size, kEtch, align, bold, family, maxw, 0.0,
         CAIRO_FONT_SLANT_NORMAL, spacing);
    text(cr, s, x, y, size, kInk, align, bold, family, maxw, 0.0,
         CAIRO_FONT_SLANT_NORMAL, spacing);
}

// 0..1 -> angle (radians, cairo convention), 7 o'clock .. 5 o'clock
inline double knob_angle(double norm)
{
    const double deg = -150.0 + 300.0 * norm;      // 0 = 12 o'clock
    return (deg - 90.0) * M_PI / 180.0;
}

inline cairo_pattern_t* body_gradient()
{
    cairo_pattern_t* g = cairo_pattern_create_linear(0, 0, 0, H);
    cairo_pattern_add_color_stop_rgb(g, 0, kBodyTop.r, kBodyTop.g, kBodyTop.b);
    cairo_pattern_add_color_stop_rgb(g, 1, kBodyBottom.r, kBodyBottom.g, kBodyBottom.b);
    return g;
}

inline cairo_pattern_t* face_gradient()
{
    cairo_pattern_t* g = cairo_pattern_create_linear(0, 12, 0, 336);
    cairo_pattern_add_color_stop_rgb(g, 0, kFaceTop.r, kFaceTop.g, kFaceTop.b);
    cairo_pattern_add_color_stop_rgb(g, 1, kFaceBottom.r, kFaceBottom.g, kFaceBottom.b);
    return g;
}

// ---- parts -----------------------------------------------------------
// Metal-flake speckle: a deterministic sprinkle of tiny bright dots.
inline void flakes(cairo_t* cr, double x, double y, double w, double h, int count)
{
    for (int i = 0; i < count; ++i) {
        const double u = std::fmod(std::sin(i * 12.9898 + 78.233) * 43758.5453, 1.0);
        const double v = std::fmod(std::sin(i * 39.3467 + 11.129) * 24634.6345, 1.0);
        const double a = std::fabs(std::sin(i * 78.233 + 3.77));
        const double px = x + std::fabs(u) * w;
        const double py = y + std::fabs(v) * h;
        cairo_arc(cr, px, py, 0.55 + 0.45 * a, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, 0.85, 0.72, 0.55, 0.05 + 0.14 * a);
        cairo_fill(cr);
    }
}

inline void screw(cairo_t* cr, double x, double y, double r, bool dark = false)
{
    cairo_new_path(cr);
    cairo_pattern_t* g = cairo_pattern_create_radial(x - r * 0.4, y - r * 0.4, r * 0.1, x, y, r);
    if (dark) {
        cairo_pattern_add_color_stop_rgb(g, 0, 0.55, 0.55, 0.55);
        cairo_pattern_add_color_stop_rgb(g, 1, 0.20, 0.20, 0.20);
    } else {
        cairo_pattern_add_color_stop_rgb(g, 0, 0.92, 0.92, 0.90);
        cairo_pattern_add_color_stop_rgb(g, 1, 0.45, 0.45, 0.43);
    }
    cairo_arc(cr, x, y, r, 0, 2 * M_PI);
    cairo_set_source(cr, g);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(g);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.6);
    cairo_set_line_width(cr, 0.6);
    cairo_stroke(cr);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.7);
    cairo_set_line_width(cr, r * 0.28);
    cairo_move_to(cr, x - r * 0.6, y - r * 0.15); cairo_line_to(cr, x + r * 0.6, y + r * 0.15);
    cairo_move_to(cr, x - r * 0.15, y + r * 0.6); cairo_line_to(cr, x + r * 0.15, y - r * 0.6);
    cairo_stroke(cr);
}

// Black plastic knob: conical skirt, glossy top face and a cream pointer
// line, lit from the top left (the lighting does not rotate).
inline void knob(cairo_t* cr, double cx, double cy, double r, double norm)
{
    const double a = knob_angle(norm);
    cairo_new_path(cr);

    // cast shadow
    cairo_pattern_t* sh = cairo_pattern_create_radial(cx + r * 0.14, cy + r * 0.20, r * 0.75,
                                                      cx + r * 0.14, cy + r * 0.20, r * 1.3);
    cairo_pattern_add_color_stop_rgba(sh, 0, 0, 0, 0, 0.45);
    cairo_pattern_add_color_stop_rgba(sh, 1, 0, 0, 0, 0.0);
    cairo_arc(cr, cx + r * 0.14, cy + r * 0.20, r * 1.3, 0, 2 * M_PI);
    cairo_set_source(cr, sh);
    cairo_fill(cr);
    cairo_pattern_destroy(sh);

    // skirt (smooth, slightly conical)
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, r, 0, 2 * M_PI);
    cairo_pattern_t* sk = cairo_pattern_create_linear(cx - r * 0.8, cy - r, cx + r, cy + r);
    cairo_pattern_add_color_stop_rgb(sk, 0, 0.24, 0.24, 0.24);
    cairo_pattern_add_color_stop_rgb(sk, 0.45, 0.10, 0.10, 0.10);
    cairo_pattern_add_color_stop_rgb(sk, 1, 0.03, 0.03, 0.03);
    cairo_set_source(cr, sk);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(sk);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.85);
    cairo_set_line_width(cr, r * 0.05);
    cairo_stroke(cr);

    // top face
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, r * 0.84, 0, 2 * M_PI);
    cairo_pattern_t* f = cairo_pattern_create_radial(cx - r * 0.32, cy - r * 0.38, r * 0.05,
                                                     cx, cy, r * 0.85);
    cairo_pattern_add_color_stop_rgb(f, 0, 0.34, 0.34, 0.34);
    cairo_pattern_add_color_stop_rgb(f, 0.55, 0.12, 0.12, 0.12);
    cairo_pattern_add_color_stop_rgb(f, 1, 0.05, 0.05, 0.05);
    cairo_set_source(cr, f);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(f);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.7);
    cairo_set_line_width(cr, r * 0.03);
    cairo_stroke(cr);

    // cream pointer line, from the centre to the skirt edge
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_width(cr, r * 0.11);
    cairo_set_source_rgb(cr, 0.945, 0.902, 0.800);
    cairo_move_to(cr, cx + r * 0.18 * cos(a), cy + r * 0.18 * sin(a));
    cairo_line_to(cr, cx + r * 0.97 * cos(a), cy + r * 0.97 * sin(a));
    cairo_stroke(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);

    // tick marks around the knob, 7 o'clock .. 5 o'clock
    cairo_set_source_rgba(cr, kInk.r, kInk.g, kInk.b, 0.55);
    cairo_set_line_width(cr, 0.9);
    for (int i = 0; i <= 10; ++i) {
        const double ta = knob_angle(i / 10.0);
        const double r0 = r * 1.10, r1 = r * (i % 5 == 0 ? 1.24 : 1.18);
        cairo_move_to(cr, cx + r0 * cos(ta), cy + r0 * sin(ta));
        cairo_line_to(cr, cx + r1 * cos(ta), cy + r1 * sin(ta));
    }
    cairo_stroke(cr);
}

inline void footswitch(cairo_t* cr, double cx, double cy)
{
    // hex nut
    const double rn = 19;
    cairo_new_path(cr);
    for (int i = 0; i < 6; ++i) {
        const double t = M_PI / 6 + i * M_PI / 3;
        if (i == 0) cairo_move_to(cr, cx + rn * cos(t), cy + rn * sin(t));
        else        cairo_line_to(cr, cx + rn * cos(t), cy + rn * sin(t));
    }
    cairo_close_path(cr);
    cairo_pattern_t* g = cairo_pattern_create_linear(cx - rn, cy - rn, cx + rn, cy + rn);
    cairo_pattern_add_color_stop_rgb(g, 0, 0.92, 0.92, 0.90);
    cairo_pattern_add_color_stop_rgb(g, 1, 0.38, 0.38, 0.37);
    cairo_set_source(cr, g);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(g);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.6);
    cairo_set_line_width(cr, 0.8);
    cairo_stroke(cr);
    // threaded collar
    cairo_arc(cr, cx, cy, 13.5, 0, 2 * M_PI);
    cairo_set_source_rgb(cr, 0.55, 0.55, 0.54);
    cairo_fill(cr);
    // plunger
    cairo_pattern_t* p = cairo_pattern_create_radial(cx - 3, cy - 4, 1, cx, cy, 10);
    cairo_pattern_add_color_stop_rgb(p, 0, 1.0, 1.0, 1.0);
    cairo_pattern_add_color_stop_rgb(p, 0.5, 0.80, 0.80, 0.79);
    cairo_pattern_add_color_stop_rgb(p, 1, 0.45, 0.45, 0.44);
    cairo_arc(cr, cx, cy, 9.5, 0, 2 * M_PI);
    cairo_set_source(cr, p);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(p);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.5);
    cairo_stroke(cr);
}

// Red CHECK lamp: a warm glow when lit, a dark red lens when off.
inline void led(cairo_t* cr, double cx, double cy, bool lit)
{
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, 5.5, 0, 2 * M_PI);
    cairo_set_source_rgb(cr, 0.25, 0.25, 0.25);
    cairo_fill(cr);
    if (lit) {
        cairo_pattern_t* glow = cairo_pattern_create_radial(cx, cy, 2, cx, cy, 14);
        cairo_pattern_add_color_stop_rgba(glow, 0, 1.0, 0.22, 0.12, 0.55);
        cairo_pattern_add_color_stop_rgba(glow, 1, 1.0, 0.22, 0.12, 0.0);
        cairo_arc(cr, cx, cy, 14, 0, 2 * M_PI);
        cairo_set_source(cr, glow);
        cairo_fill(cr);
    }
    cairo_pattern_t* g = cairo_pattern_create_radial(cx - 1.2, cy - 1.4, 0.5, cx, cy, 4.2);
    if (lit) {
        cairo_pattern_add_color_stop_rgb(g, 0, 1.0, 0.86, 0.80);
        cairo_pattern_add_color_stop_rgb(g, 0.4, 1.0, 0.20, 0.10);
        cairo_pattern_add_color_stop_rgb(g, 1, 0.65, 0.03, 0.02);
    } else {
        cairo_pattern_add_color_stop_rgb(g, 0, 0.55, 0.22, 0.20);
        cairo_pattern_add_color_stop_rgb(g, 1, 0.22, 0.03, 0.02);
    }
    cairo_arc(cr, cx, cy, 4.2, 0, 2 * M_PI);
    cairo_set_source(cr, g);
    cairo_fill(cr);
    cairo_pattern_destroy(g);
}

// The model name in the pedal's own lettering, with a copper rule.
inline void logo(cairo_t* cr)
{
    printed(cr, "Understudy", W / 2, 222, 41, kCenter, "DejaVu Sans", 214.0);
    printed(cr, "MONOPHONIC OCTAVE DIVIDER", W / 2, 252, 10.0, kCenter, "DejaVu Sans", 0.0, 1.6);
    // copper hairline under the name
    cairo_set_source_rgba(cr, kCopper.r, kCopper.g, kCopper.b, 0.85);
    cairo_set_line_width(cr, 1.1);
    cairo_move_to(cr, 76, 266); cairo_line_to(cr, W - 76, 266);
    cairo_stroke(cr);
}

// ---- layers ----------------------------------------------------------
enum Layer {
    kLayerBody   = 1 << 0,   // box, face, print, footswitch, maker line
    kLayerKnobs  = 1 << 1,   // OCT 2 / OCT 1
    kLayerDirect = 1 << 2,   // DIRECT LEVEL
    kLayerLed    = 1 << 3,
    kLayerAll    = 0xff
};

inline double norm(const State& s, int p)
{
    for (const Control& c : kControls)
        if (c.param == p)
            return (s.value[p] - c.min) / (c.max - c.min);
    return 0.0;
}

inline void draw(cairo_t* cr, const State& s, unsigned layers = kLayerAll)
{
    if (layers & kLayerBody) {
        // enclosure
        cairo_new_path(cr);
        cairo_pattern_t* g = body_gradient();
        rounded_rect(cr, 1, 1, W - 2, H - 2, 9, 9, 9, 9);
        cairo_set_source(cr, g);
        cairo_fill_preserve(cr);
        cairo_pattern_destroy(g);
        cairo_set_source_rgba(cr, 0, 0, 0, 0.55);
        cairo_set_line_width(cr, 1.5);
        cairo_stroke(cr);
        rounded_rect(cr, 3, 3, W - 6, H - 6, 7, 7, 7, 7);
        cairo_set_source_rgba(cr, 1, 1, 1, 0.35);
        cairo_set_line_width(cr, 1.0);
        cairo_stroke(cr);

        // metal-flake face plate
        cairo_new_path(cr);
        rounded_rect(cr, 14, 12, W - 28, 324, 6, 6, 6, 6);
        cairo_pattern_t* fg = face_gradient();
        cairo_set_source(cr, fg);
        cairo_fill_preserve(cr);
        cairo_pattern_destroy(fg);
        cairo_save(cr);
        cairo_clip(cr);
        flakes(cr, 14, 12, W - 28, 324, 900);
        cairo_restore(cr);
        cairo_set_source_rgba(cr, 0, 0, 0, 0.45);
        cairo_set_line_width(cr, 1.2);
        cairo_stroke(cr);
        rounded_rect(cr, 16.5, 14.5, W - 33, 319, 5, 5, 5, 5);
        cairo_set_source_rgba(cr, 1, 1, 1, 0.22);
        cairo_set_line_width(cr, 0.8);
        cairo_stroke(cr);

        // CHECK lamp legend and knob legends
        printed(cr, "CHECK", W / 2, 26.0, 9.0, kCenter, "DejaVu Sans", 0.0, 1.0);
        printed(cr, "OCT 2", KX[0], 158.0, 13.0, kCenter, "DejaVu Sans Condensed", 0.0, 0.6);
        printed(cr, "OCT 1", KX[1], 158.0, 13.0, kCenter, "DejaVu Sans Condensed", 0.0, 0.6);
        printed(cr, "DIRECT", DIR_X, 152.0, 8.5, kCenter, "DejaVu Sans Condensed", 0.0, 0.8);

        logo(cr);

        // maker line: the "dataforte" wordmark set in Bitcount Grid Double.
        // The outline is baked into BrandPath.hpp (tools/gen_brand.py) so the
        // UI and the modgui look the same without the font installed.
        set(cr, kInk);
        us_brand::draw(cr, W / 2, 322.0, 20.0);

        // thumb screw under the footswitch
        screw(cr, W / 2, 421, 5.0, true);
        footswitch(cr, FOOT_X, FOOT_Y);
    }

    if (layers & kLayerKnobs)
        for (int i = 0; i < 2; ++i)
            knob(cr, KX[i], KNOB_Y, KNOB_R, norm(s, i == 0 ? P_OCT2 : P_OCT1));

    if (layers & kLayerDirect)
        knob(cr, DIR_X, DIR_Y, DIR_R, norm(s, P_DIRECT));

    if (layers & kLayerLed)
        led(cr, LED_X, LED_Y, s.value[P_BYPASS] < 0.5f);
}

} // namespace us_art
