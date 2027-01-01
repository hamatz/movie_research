#pragma once
#include "cast/ren/dialogue.hpp"
#include "cast/ren/release.hpp"
void floating(C* c, double t, int j, double strength) {
    cairo_save(c);
    cairo_scale(c, W / F, W / F);
    dust(c, t, j, strength);
    cairo_restore(c);
}
void glints(C* c, int n, bool left) {
    double x = left ? 138 : 754;
    sparkle(c, n / 24., x, 458, 266, 242, .36);
}
void echo(C* c, Art& art, Mark m, int n, int index) {
    Sound q = lines[n];
    if (!q.cut)
        exit(16);
    bool small = n < 1272;

    Beat k = {n, {q.width, q.gap, q.jaw, q.round, .073, q.teeth, 0, q.tongue, .014}, q.key};
    cairo_save(c);
    lowerFace(c, art, m, index, small ? Head::Small : Head::Aoi, k, q.jaw);
    cairo_translate(c, m.x, m.y);
    cairo_rotate(c, m.ang);
    cairo_scale(c, m.w, m.w);
    drawn(c, q, small ? 22. : 38.);
    cairo_restore(c);
}

void reverse(C* c, Key b, Board& sheet, Art& back, int n, double q) {
    double t = n / 24.;
    bool aoi = b.board == "echo", name = b.board == "name";
    cairo_save(c);
    cairo_scale(c, W / F, W / F);
    back.draw(c);
    cairo_restore(c);
    glints(c, n, aoi);
    ren::Acting acting;
    if (name && std::getenv("STUDIO_MOTION")) {
        // The hand has its own joints over the clean shirt on drawing 9.
        b.k = n < 2040 ? 6 : 9;
        acting.drawing = n < 2040 ? 1424 : 2105;
        acting.body = direction::posture(n);
    }
    auto m = sheet.marks.at(b.k);
    {
        studio::Layer actor(c);
        // A breath displaces the drawing and its paint together. Shoulders stay
        // in the field even when the camera pulls away from a speaking face.
        double pulse = 1.28 * sin(t * 3.47 + .2) + .33 * sin(t * 5.);
        if (acting.drawing >= 0) {
            if (n < 2040)
                acting.body.place(c, 514, 376, 2.27, m.x, m.y);
            else
                acting.body.place(c, 536, 347, 2.185, m.x, m.y);
        } else {
            cairo_translate(c, b.x, b.y + pulse);
            cairo_scale(c, b.z, b.z);
        }
        if (aoi)
            cairo_push_group(c);
        cairo_save(c);
        cairo_rectangle(c, aoi ? 4 : 11, 10, aoi ? 411 : 404, aoi ? 397 : 394);
        cairo_clip(c);
        if (name) {
            Sound qn = lines[n];
            if (!qn.cut)
                exit(17);
            ren::articulate(c, sheet, b.k, m,
                            {n, qn.width, qn.gap, qn.jaw, qn.round, qn.teeth, qn.tongue, qn.key},
                            ren::name(b.k), acting);
            if (acting.drawing >= 0 && n >= 2040)
                ren::release(c, sheet.art.s, direction::frame(n), acting.body);
        } else {
            cairo_set_source_surface(c, sheet.art.s, -((b.k - 1) % 3) * 418, -((b.k - 1) / 3) * 418);
            cairo_pattern_set_filter(cairo_get_source(c), CAIRO_FILTER_BILINEAR);
            cairo_paint(c);
        }
        if (aoi) {
            if (n >= 1782)
                perform(c, sheet.art, m, n, b.k - 1);
            else
                echo(c, sheet.art, m, n, b.k - 1);
            double w = 10.6 * sin(3.62 * t) + 4.8 * cos(4.72 * t);
            wisp(c, 105, 35, 67, 71, -11, 177, 60, 229, w, .79, .81);
            wisp(c, 109, 48, 57, 143, 16, 243, 99, 304, -w * .8, .71, .67);
            wisp(c, 329, 177, 281, 255, 262, 288, 307, 331, w, .83, .53, 0xffead1);
        } else if (name) {

            auto x = m.tearX, y = m.tearY;
            double gl = .5 - .48 * cos(4.75 * t);
            glow(c, x + 4, y, 7, .22 + .28 * gl);
            ellipse(c, x + 4, y, .88, .91, 0xfff7ed, .87);
            if (n >= 2040) {
                double u = ramp(n, 2044, 2110), py = y + 52 * u * u, px = x - 4 * u + 6 * u * u;
                cairo_move_to(c, x, y);
                cairo_curve_to(c, x - 1, y + 6, px - 1, py - 4, px, py);
                stroke(c, 0xffe8cd, .83, .67);
                ellipse(c, px + .44, py + .68, 1.51, 2.86, 0x8c423d, .59);
                ellipse(c, px, py, 1.52, 2.63, 0xffefdf, .57);
                ellipse(c, px - .5, py + .54, .91, 1.21, 0xfff9ee, .92);
                glow(c, px, py, 8, .44 * gl);
            }
        }
        cairo_restore(c);
        if (aoi) {
            cairo_pop_group_to_source(c);
            double density = n < 1300 ? .979 : (n < 1900 ? .925 : .852);
            cairo_paint_with_alpha(c, density);
        }
    }
    floating(c, t, aoi ? 2 : 1, aoi ? 1. : .93);
}
// High resolution faces are the very same two plates used for B at 35s.
void closeup(C* c, Desk& d, Key b, int n, double q) {
    double t = n / 24.;
    cairo_save(c);
    cairo_scale(c, W / F, W / F);
    direction::frameShot(c, n);
    if (b.board == "agree") {
        d.ren.draw(c);
        directEyes(c, d.ren, n, Head::Reply);
        perform(c, d.ren, {783, 657, .12, 74, 0xd39b87, 0, 0}, n);
        double a = ramp(n, 1548, 1574);
        shine(c, 584 + 101 * a, 354 + 10 * a, .49 + .28 * sin(6 * t), 1.58);
        shine(c, 949 + 41 * a, 407 + 10 * a, .6 - .21 * cos(8 * t), 1.46);
        wisp(c, 1623, -51, 1446, 132, 1251, 526, 1411, 854, 35 * sin(3.2 * t), 2.3, .61);
        sparkle(c, t, 1102, 674, 233, 179, .42);
        dust(c, t, 1, .81);
    } else {
        d.now.draw(c);
        if (b.k == 3) {
            double x = -6, y = 6;
            x += 2.3 * ramp(n, 2005, 2008) - 3.6 * ramp(n, 2021, 2024);
            y += 2.4 * ramp(n, 2021, 2025);
            int seq[] = {0, 1, 2, 3, 3, 3, 2, 1, 0};
            if (n >= 1996 && n < 2005)
                blink(c, d, seq[n - 1996]);
            else
                for (int i = 0; i < 2; i++)
                    eye(c, d, i, x, y, .23);
        } else
            inspect(c, d, n, 0);
        if (b.k == 1)
            echo(c, d.now, {989, 638, .046, 43, 0xd29c94, 0, 0}, n, 0);
        else
            perform(c, d.now, {989, 638, .046, 43, 0xd29c94, 0, 0}, n);
        wisp(c, 636, -12, 385, 119, 313, 534, 598, 702, 24 * sin(t * 3.55) + 9 * sin(t * 6.61), 1.88,
             .76);
        wisp(c, 579, -10, 490, 238, 71, 382, 392, 558, 32 * sin(t * 2.99 + .54), 1.69, .91);
        wisp(c, 1406, 259, 1381, 420, 1127, 741, 1388, 919, 23 * sin(t * 3.1 - .44), 1.75, .58, 0xfadbdb,
             0x986c80);
        shine(c, 1494, 203, .39 * pow(std::max(0., cos(t * 3.1)), 8), 1.42);
        sparkle(c, t, 173, 604, 223, 152, .41);
        dust(c, t, 2, .87 + .14 * b.k);
        if (b.k == 3) {
            glow(c, 777, 836, 452, .21);
            cairo_save(c);
            cairo_set_operator(c, CAIRO_OPERATOR_ADD);
            for (int i = 0; i < 25; i++) {
                auto p = seeds[i + 16];
                double v = wrap(p.a + .247 * t, 1.);
                double x = (i % 3 == 1 ? 1200 : 503) + 298 * p.b + 71 * v, y = 991 - 869 * v;
                glow(c, x, y, 18 + 28 * p.c, .72 * sin(v * 3.14));
                ellipse(c, x, y, 1.7 + p.d, 2 + p.d, 0xffdb96, sin(3.14 * v));
            }
            cairo_restore(c);
        }
    }
    cairo_restore(c);
}
void clench(C* c, Art& hand, Key b, int n) {
    if (b.k < 1 || b.k > 6)
        exit(9);
    cairo_save(c);
    cairo_scale(c, W / F, W / F);
    double compress = ramp(n, 1407, 1418), release = ramp(n, 1418, 1424);
    double v = (n < 1418 ? 0 : sin((n - 1418) * 2.71) * .96);
    camera(c, b.z + .017 * compress - .007 * release, 839, 565);
    hand.draw(c, b.k - 1, 2 * compress + v, -5 * compress + 2 * release - .68 * v);
    glow(c, 1337, 158, 651, .072 - .034 * compress);
    dust(c, n / 24., 1, .54);
    cairo_restore(c);
}
