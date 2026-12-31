#pragma once
#include "native/core/drawing.hpp"
#include "native/actors/teeth.hpp"
#include <string>
#include <sstream>
#include <cstdint>
#include <iostream>
// The same timing can be performed by a profile, a smile, or a frontal face.
// Gaps/widths are in units of the half-width of each character's own mouth.
struct Sound {
    int frame, cut;
    double width, gap, jaw, round, teeth, tongue;
    std::string key;
};
std::map<int, Sound> lines;
void readScore(const char* name) {
    std::ifstream input(name);
    std::string row;
    std::getline(input, row);
    int prev = -1;
    while (std::getline(input, row)) {
        std::istringstream r(row);
        Sound q{};
        if (!(r >> q.frame >> q.cut >> q.width >> q.gap >> q.jaw >> q.round >> q.teeth >> q.tongue >>
              q.key) ||
            q.frame <= prev || q.width <= 0 || q.width > 1.27 || q.gap < 0 || q.gap > 1.32 ||
            q.jaw < 0 || q.jaw > .7 || q.round < 0 || q.round > 1 || q.teeth < 0 || q.teeth > .5 ||
            q.tongue < 0 || q.tongue > 1 || (q.key == "m" && q.gap != 0))
            std::exit(14);
        lines.emplace(q.frame, q);
        prev = q.frame;
    }
    if (prev < 0)
        std::exit(15);
}
void soft(C* c, double x, double y, double a, double b, int col, double alpha) {
    if (a <= 0 || b <= 0)
        return;
    cairo_save(c);
    cairo_translate(c, x, y);
    cairo_scale(c, a, b);
    auto g = cairo_pattern_create_radial(0, 0, 0, 0, 0, 1);
    for (double k : {0., .35, 1.})
        cairo_pattern_add_color_stop_rgba(g, k, (col >> 16) / 255., ((col >> 8) & 255) / 255.,
                                          (col & 255) / 255., alpha * (1 - fade(k)));
    cairo_set_source(c, g);
    dot(c, 0, 0, 1.);
    cairo_pattern_destroy(g);
    cairo_restore(c);
}
// The line turns into a broad soft edge toward the lower lip. The corners
// remain on the cheek, including the moment the teeth touch behind a smile.
struct LipStyle {
    bool lightInk = true;
    bool compressed = false;
    double profile = 0, smile = 0, edge = .956, vertical = 0, corner = 0, ink = 1, gloss = .68;
};
void drawLips(C* c, const Sound& q, double r, LipStyle style) {
    arch::Maxilla row(c, q.frame);
    bool girl = style.lightInk;
    double w = q.width, h = q.gap, o = q.round, jaw = q.jaw;
    double profile = style.profile, smile = style.smile;
    double part = fade(h / .18), roundness = clamp(o * .82 + .21 * part, 0., 1.);
    double lift = smile * (1 - .56 * o) - (smile == 0 && profile == 0 ? (girl ? .043 : .092) : 0.);
    double y0 = lift - .306 * h - .017 * jaw;
    double y1 = y0 + h + .035 * jaw;
    if (profile == 0)
        y0 -= (smile > .01 ? .022 : .043) * fade((q.teeth - .08) / .105) * part *
              (1. - fade((h - .21) / .34));
    double width = clamp(1.04 / r, .033, .091) * style.ink;
    int ink = girl ? 0x67333a : 0x522932;
    cairo_save(c);
    cairo_set_line_join(c, CAIRO_LINE_JOIN_ROUND);
    cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
    if (profile != 0) {
        // Place the near edge just inside the skin silhouette, even on /u/.
        cairo_scale(c, profile, 1);
        cairo_translate(c, style.edge - w, style.vertical);
    } else
        cairo_translate(c, row.purse(o, h), .032 * jaw);
    double l = -w, rr = w, shift = row.bow(w, h, o);
    double a = (.11 - .25 * smile) * h + .037 * part;
    double b = profile ? .119 * h : (.085 + .054 * o) * h + .011 * part;
    if (profile) {
        y0 -= .004;
        y1 -= .012 * part;
        b = -.035 * h;
        shift = .309 * w;
        b += style.corner;
        if (style.compressed) {
            a -= .019;
            y0 -= .039;
            y1 -= .043;
            b += .016;
        }
    }
    // Tangent through the centre of the upper lip. Never draw an oval
    // contour around the closed mouth, even during a held consonant.
    auto top = [&]() {
        cairo_move_to(c, l, a);
        cairo_curve_to(c, l + (.456 - .387 * roundness) * w, a + (y0 - a) * (.56 + .13 * roundness),
                       shift - .52 * w, y0 - .009 * h, shift, y0);
        cairo_curve_to(c, shift + .43 * w, y0, rr - (.46 - .41 * roundness) * w,
                       b + (y0 - b) * (.58 + .19 * roundness), rr, b);
    };
    auto bottom = [&]() {
        // When almost closed, follow the ink curve back precisely. This
        // keeps a sliver of teeth from flashing inside a closing smile.
        double fullness = fade(h / .285);
        double bulge = profile ? .048 : .143;
        auto approach = [&](double narrow, double open) { return narrow + (open - narrow) * fullness; };
        cairo_curve_to(c, rr - w * approach(.46 - .41 * roundness, bulge * (1 - o)),
                       b + (y1 - b) * approach(.58 + .19 * roundness, .62 + .08 * o), shift + .43 * w,
                       y1, shift, y1);
        cairo_curve_to(c, shift - approach(.52, .50) * w, y1 - .007 * h,
                       l + w * approach(.456 - .387 * roundness, .24 - .19 * roundness),
                       a + (y1 - a) * approach(.56 + .13 * roundness, .66), l, a);
    };
    double shadow = profile ? .30 : 1.;
    soft(c, 0, y0 - .014, w * .95, .101, 0x97545b, .22);
    soft(c, shift, y1 + .039, w * .952, .143, 0xc46567, .24 * shadow);
    if (h > .008) {
        cairo_save(c);
        top();
        bottom();
        cairo_close_path(c);
        cairo_clip(c);
        auto bowl = cairo_pattern_create_linear(0, y0, 0, y1);
        cairo_pattern_add_color_stop_rgb(bowl, 0, .227, .118, .169);
        cairo_pattern_add_color_stop_rgb(bowl, .54, girl ? .44 : .375, .176, .22);
        cairo_pattern_add_color_stop_rgb(bowl, 1, .56, .238, .28);
        cairo_set_source(c, bowl);
        cairo_paint(c);
        cairo_pattern_destroy(bowl);
        double tongue = y1 - h * (.132 + .438 * q.tongue);
        cairo_save(c);
        cairo_translate(c, shift - .078 * w, tongue + h * .417);
        cairo_scale(c, w * (.71 - .15 * o), h * .424);
        rgba(c, girl ? 0xc37179 : 0xaf5962, .89);
        dot(c, 0, 0, 1);
        cairo_restore(c);
        soft(c, shift - .088 * w, tongue + .23 * h, w * .584, h * .26, 0xee8d8c, .62);
        row.enamel(c, h, q.teeth);
        cairo_restore(c);
        cairo_move_to(c, rr, b);
        bottom();
        rgba(c, ink, .42 * part);
        cairo_set_line_width(c, width * .49);
        cairo_stroke(c);
    }
    top();
    rgba(c, ink, .926);
    cairo_set_line_width(c, width * (1.27 - .43 * part));
    cairo_stroke(c);
    soft(c, l + .027, a, .091, .048, ink, .51);
    soft(c, rr - .025, b, .078, .06, ink, .45);
    double sheen = y1 + .083 + .026 * jaw;
    soft(c, shift - .053 * w, sheen, w * .42, .062, 0xffcfb2, .37 * shadow);
    soft(c, shift + .037 * w, sheen, w * .174, .027, 0xfff9e5, style.gloss * shadow);
    soft(c, shift * .54, y1 + .236 + .1 * jaw, w * .414, .082, 0x9f524c, .256 * shadow);
    cairo_restore(c);
}
// Remove the original ink only within the artist's registration window.
void pad(C* c, int rgb, double rx, double ry) {
    cairo_save(c);
    cairo_scale(c, rx, ry);
    auto g = cairo_pattern_create_radial(0, 0, 0, 0, 0, 1);
    for (double d : {0., .75, 1.})
        cairo_pattern_add_color_stop_rgba(g, d, (rgb >> 16) / 255., ((rgb >> 8) & 255) / 255.,
                                          (rgb & 255) / 255., d < 1 ? 1. : 0.);
    cairo_set_source(c, g);
    dot(c, 0, 0, 1.01);
    cairo_pattern_destroy(g);
    cairo_restore(c);
}
