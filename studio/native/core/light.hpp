#pragma once
#include "native/core/drawing.hpp"
// One lock of hair. A cubic whose root stays put, the free end trailing its root.
void wisp(C* c, double x, double y, double bx, double by, double cx, double cy, double dx, double dy,
          double wind, double width, double alpha, int col = 0xfff5d6, int shade = 0x85596c) {
    for (int pass = 0; pass < 2; pass++) {
        cairo_move_to(c, x + pass * .7, y);
        cairo_curve_to(c, bx + wind * .16, by, cx + wind * .68, cy - wind * .18, dx + wind,
                       dy + wind * .26 + pass * 1.3);
        stroke(c, pass ? col : shade, width * (pass ? 1. : 1.52), alpha * (pass ? 1. : .29));
    }
}
void shine(C* c, double x, double y, double amount, double radius = 1) {
    cairo_save(c);
    cairo_set_operator(c, CAIRO_OPERATOR_ADD);
    glow(c, x, y, 21 * radius, .5 * amount);
    ellipse(c, x, y, 7 * radius, 1.2 * radius, 0xffecb4, .89 * amount, -.34);
    ellipse(c, x, y, .86 * radius, 4.8 * radius, 0xffecb4, .64 * amount, -.30);
    cairo_restore(c);
}
