#pragma once
#include "native/core/drawing.hpp"
#include "native/core/light.hpp"
#include "direction.hpp"
struct Desk {
    Art lift{"aoi/gaze_rise.png", 2, 4}, ren{"ren/gaze_ren.png"}, past{"aoi/gaze_remember.png"},
        now{"aoi/gaze_search.png"};
    Art lid{"aoi/gaze_blink.png", 2, 2}, small{"aoi/gaze_between.png", 2, 2};
    Art nod{"aoi/gaze_nod.png", 1, 2}, down{"aoi/gaze_down.png", 2, 2}, arc{"aoi/gaze_arc.png"},
        smile{"aoi/gaze_smile.png", 2, 2};
    Art breath{"ren/gaze_breath.png", 2, 2};
};
// Tiny light particles move independently of the head; avoid the eyes and lips.
void dust(C* c, double u, int which, double level = 1) {
    cairo_save(c);
    cairo_set_operator(c, CAIRO_OPERATOR_ADD);
    for (int i = 0; i < 48; ++i) {
        auto p = seeds[i];
        double v = wrap(p.a + (.116 + .117 * p.e) * u, 1.);
        double x = 98 + 1470 * p.c + 110 * v + 26 * sin(6 * v + 9 * p.d);
        if (which == 0)
            x += 120;
        if (which == 1)
            x = 1270 + .29 * x;
        double y = 1050 - v * 1220 + 77 * (p.e - .5);
        double r = .78 + 3.2 * p.b * p.b;
        double a =
            level * ramp(v, .08, .27) * ramp(1. - v, .0, .37) * (.74 + .22 * cos(17 * p.c + u * 3.24));
        if (which == 2 && x > 650 && x < 1350 && y > 155 && y < 720)
            a *= .08;
        if (which == 0 && x > 660 && x < 1250 && y > 164 && y < 710)
            a *= .11;
        if (which == 2 && x < 195)
            a *= .31;
        glow(c, x, y, r * 7.7, .65 * a);
        ellipse(c, x, y, r, r, 0xffeec4, .98 * a);
    }
    cairo_restore(c);
}
void sparkle(C* c, double t, double x, double y, double w, double h, double strength) {
    cairo_save(c);
    cairo_set_operator(c, CAIRO_OPERATOR_ADD);
    for (int i = 0; i < 90; i++) {
        auto p = seeds[i + 59];
        double z = pow(std::max(0., sin(t * (2.1 + 3 * p.e) + p.b * 29)), 9) * strength;
        double cx = x + w * p.a + 6 * sin(t * 2.64 + 6 * p.b),
               cy = y + h * p.c + 3 * cos(15 * p.b + t * 2.56);
        double l = 1.2 + 8 * p.d;
        ellipse(c, cx, cy, l, .42 * l, 0xfff6c1, z);
        glow(c, cx, cy, l * 3, .43 * z);
    }
    cairo_restore(c);
}
