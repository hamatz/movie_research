#pragma once
#include "native/actors/look.hpp"
#include <map>
#include <string>
#include <vector>
// All measurements below are in the original 1672-wide character field.
// The neutral reference is the previous head cel, before lens and compositing.
namespace glance {

using Pose = studio::Look;
using Socket = studio::Socket;
double mix(double a, double b, double t) {
    return a + (b - a) * t;
}
double bez(double a, double b, double c, double d, double t) {
    double u = 1. - t;
    return u * u * (u * a + 3 * t * b) + t * t * (3 * u * c + t * d);
}
// The iris is a painted disc attached to a rotating eye. Its limbus foreshortens
// horizontally, but the light on the surface of the cornea trails the iris.
struct Gem {
    bool right;
    double x, y, rx, ry, shine;
};
Gem gaze(int index, int side, Pose q, Socket r) {
    double a = cos(r.roll), b = sin(r.roll);
    double vx = q.x * (side ? .76 : .96), vy = q.y * (side ? .97 : .95);
    double x = a * vx + b * vy, y = -b * vx + a * vy;
    double rx = (side ? 49.1 : 47.95) * sqrt(1. - pow((x + (side ? -8 : 6)) / 106., 2));
    return {bool(side), x, y, rx, 55.6 * sqrt(1. - pow(y / 99., 2)), q.light};
}
void iris(C* c, auto& d, Gem p) {
    double x = p.right ? 1160.6 : 799, y = p.right ? 357.2 : 354.7;
    cairo_save(c);
    cairo_translate(c, p.x, p.y);
    cairo_scale(c, p.rx / 48., p.ry / 55.6);
    // The back and sides of the eye are always opaque. The lid can reveal
    // a little more of the iris than in the neutral drawing.
    ellipse(c, 0, 0, 48.6, 56.2, 0x4b3442);
    cairo_scale(c, 48, 55.6);
    cairo_arc(c, 0, 0, 1, 0, TAU);
    cairo_clip(c);
    cairo_scale(c, 1. / 48, 1. / 55.6);
    auto base = cairo_pattern_create_linear(0, -54, 0, 56);
    stop(base, 0, 0x392938);
    stop(base, .6, 0x734b48);
    stop(base, .93, 0xbb784c);
    stop(base, 1., 0x483345);
    cairo_set_source(c, base);
    cairo_paint(c);
    cairo_pattern_destroy(base);
    // Preserve both individual painted irises. No piece of eyelash or skin
    // is part of this texture. The upper edge will also receive a lid shadow.
    cairo_save(c);
    cairo_move_to(c, -50, -32);
    cairo_curve_to(c, -25, -54, 19, -55, 50, -32);
    cairo_line_to(c, 50, 43);
    cairo_curve_to(c, 14, 52, -14, 52, -50, 45);
    cairo_close_path(c);
    cairo_clip(c);
    cairo_translate(c, -x, -y);
    d.now.draw(c);
    cairo_restore(c);
    // Repaint the very top where a raised eyelid exposes the limbus.
    auto sh = cairo_pattern_create_linear(0, -51, 0, -23);
    stop(sh, 0., 0x2e2636, .75);
    stop(sh, 1., 0x3d283a, 0);
    cairo_set_source(c, sh);
    cairo_paint(c);
    cairo_pattern_destroy(sh);
    // Reduce the white core in shadow. Its position is dictated by the
    // light, independent of where the pupil is looking.
    double gx = p.right ? -26.4 : -26.8, gy = p.right ? -26.4 : -27.;
    double vx = gx - p.x * .41, vy = gy - p.y * .33;
    ellipse(c, gx, gy, 10.4, 6.9, 0x634354, .81 + .133 * (1. - p.shine), -.46);
    glow(c, vx, vy, 12.1, .21 * p.shine);
    ellipse(c, vx, vy, 8.5, 4.7, 0xffb97d, .48 + .32 * p.shine, -.46);
    ellipse(c, vx - .2, vy, 7.7, 4.1, 0xfff8dc, .51 + .49 * p.shine, -.46);
    ellipse(c, vx - 1.5, vy - .2, 4.9, 2.33, 0xfffffa, .68 * p.shine, -.46);
    ellipse(c, vx + 10, vy + 2.2, 1.29, 1.09, 0xfff4d4, .61 * p.shine);
    ellipse(c, 20. - p.x * .24, 2. - p.y * .23, 1.58, 1.76, 0xffefcc, .62 * p.shine);
    cairo_restore(c);
}
// Normalised lid parameter runs from temple to nose in both eyes. A hinge
// at each canthus keeps the lashes attached. The meeting line is below centre.
struct Rim {
    bool r;
    double f, side, x0, x1, high, low, cheek;
    Rim(bool right, double amount, double cheekLift)
        : r(right), f(amount), side(r ? -1. : 1.), x0(r ? -112. : -88.), x1(r ? 75. : 68.),
          high(r ? 10.8 : .4), low(r ? -6.3 : -2.6), cheek(cheekLift) {}
    double x(double u) const { return x0 + (x1 - x0) * u; }
    double lid(double u) const {
        double top = r ? bez(high, -52., -72., low, u) : bez(high, -68., -58.8, low, u);
        double shut = bez(high + 8., 55., 53., low + 24., u);
        // A half-close still follows a round eye. The inflection passes
        // during the quick stroke, away from the held hesitation pose.
        return mix(top, shut, f) - 8.3 * sin(TAU * .50 * f) * sin(TAU * .50 * u) * ramp(f, .825, .63);
    }
    double floor(double u) const {
        double pivot = r ? .59 : .59;
        double base = r ? 50.2 : 51.4;
        double bot = u < pivot
                         ? bez(high, base - 1, base + 4, base, u / pivot)
                         : bez(base, base - 1., base - 6., low, pow((u - pivot) / (1. - pivot), 1.78));
        double shut = bez(high + 8., 55., 53., low + 24., u);
        // A tentative smile raises the lower lid before the upper lid blinks.
        // The corners stay attached and both lids meet on the usual closed arc.
        double lift = cheek * (r ? 6.2 : 7.1) * sin(TAU * .5 * u) * (1. - f);
        return mix(bot - lift, shut, .54 * f + .46 * pow(f, 3.));
    }
    double ink(double u) const {
        double d = .50 + .50 * pow(std::max(0., 1. - u), .48);
        return (14.1 + 1.3 * sin(u * 8. - 1.) + 3.0 * exp(-pow((u - .08) * 8, 2))) * d *
               ramp(u, 1., .82) * (1. - .17 * f) * ramp(u, -.019, .062);
    }
    void rim(C* c) const {
        cairo_new_path(c);
        cairo_move_to(c, x0, lid(0));
        for (int i = 1; i <= 84; i++) {
            double u = i / 84.;
            cairo_line_to(c, x(u), lid(u));
        }
        for (int i = 84; i >= 0; i--) {
            double u = i / 84.;
            cairo_line_to(c, x(u), floor(u));
        }
        cairo_close_path(c);
    }
};
template <class F1, class F2>
void strip(C* c, const Rim& m, double a, double b, F1 top, F2 bottom, int rgb, double alpha) {
    cairo_new_path(c);
    for (int i = 0; i <= 80; i++) {
        double u = mix(a, b, i / 80.);
        double x = m.x(u);
        if (i == 0)
            cairo_move_to(c, x, top(u));
        else
            cairo_line_to(c, x, top(u));
    }
    for (int i = 80; i >= 0; i--) {
        double u = mix(a, b, i / 80.);
        cairo_line_to(c, m.x(u), bottom(u));
    }
    cairo_close_path(c);
    rgba(c, rgb, alpha);
    cairo_fill(c);
}
void fibre(C* c, double x, double y, double length, double down, double curve, double width, int rgb,
           double alpha) {
    cairo_move_to(c, x + width * .36, y - .45 * width);
    cairo_rel_curve_to(c, length * .32, -.04 * down + curve, length * .58, down * .83 + curve, length,
                       down);
    cairo_curve_to(c, x + length * .56, y + .87 * down + curve + width * .6, x + length * .17,
                   y + curve + width, x - width * .24, y + .46 * width);
    cairo_close_path(c);
    rgba(c, rgb, alpha);
    cairo_fill(c);
}
// A cel of bare eyelid, inside the orbital rim. The eyebrows, temples
// and contours round the cheeks remain on the original head drawing.
void underpaint(C* c, const Rim& m) {
    cairo_save(c);
    auto g = cairo_pattern_create_linear(m.x0, 0, m.x1, 0);
    stop(g, 0, m.r ? 0xce9992 : 0xe5aa99);
    stop(g, .34, m.r ? 0xcf9a92 : 0xdaa095);
    stop(g, 1, m.r ? 0xd09a92 : 0xd49e95);
    cairo_set_source(c, g);
    cairo_save(c);
    cairo_translate(c, (m.x0 + m.x1) * .5, -2.);
    cairo_scale(c, m.r ? 119 : 105, 90);
    auto mask = cairo_pattern_create_radial(0, 0, 0, 0, 0, 1.14);
    stop(mask, 0, 0xffffff);
    stop(mask, .84, 0xffffff);
    stop(mask, 1, 0xffffff, 0.);
    cairo_mask(c, mask);
    cairo_pattern_destroy(mask);
    cairo_restore(c);
    cairo_pattern_destroy(g);
    cairo_restore(c);
    if (m.r) {
        auto h = cairo_pattern_create_radial(52, -69, 0, 52, -69, 34);
        stop(h, 0, 0xd09b92, 1.);
        stop(h, .34, 0xd09b92, .98);
        stop(h, 1, 0xd09b92, 0.);
        cairo_set_source(c, h);
        dot(c, 56, -69, 33);
        cairo_pattern_destroy(h);
    }
}
void openEye(C* c, auto& d, Gem gem, Rim m) {
    bool r = gem.right;
    double f = m.f;
    cairo_save(c);
    if (r)
        cairo_scale(c, -1, 1);
    underpaint(c, m);
    if (f < .997) {
        cairo_save(c);
        m.rim(c);
        cairo_clip(c);
        auto color = cairo_pattern_create_linear(0, -49, 0, 54);
        stop(color, 0., 0x6c515f);
        stop(color, .27, r ? 0xb694a4 : 0xbb97a2);
        stop(color, .58, r ? 0xcba6b0 : 0xdcb4b6);
        stop(color, 1., r ? 0xd3afb4 : 0xe7bfb4);
        cairo_set_source(c, color);
        cairo_paint(c);
        cairo_pattern_destroy(color);
        auto side = cairo_pattern_create_linear(m.x0, -3, m.x1, 10);
        stop(side, 0., 0x632e39, .51);
        stop(side, .16, 0xb47680, .15);
        stop(side, .43, 0xf6c3b4, 0);
        stop(side, .90, 0xc69499, 0);
        stop(side, 1., 0xce928f, .54);
        cairo_set_source(c, side);
        cairo_paint(c);
        cairo_pattern_destroy(side);
        if (!r) {
            auto sun = cairo_pattern_create_radial(-63, 42, 0, -63, 42, 32);
            stop(sun, 0., 0xffebc5, .87);
            stop(sun, 1., 0xffdfb4, 0.);
            cairo_set_source(c, sun);
            cairo_paint(c);
            cairo_pattern_destroy(sun);
        }
        cairo_save(c);
        if (r)
            cairo_scale(c, -1., 1.);
        iris(c, d, gem);
        cairo_restore(c);
        // The moving lid casts a narrow umbra and a soft penumbra across the iris.
        for (int i = 1; i <= 18; ++i) {
            double width = i * 1.14 + .15 * f * i;
            strip(
                c, m, 0., 1., [&](double t) { return m.lid(t) - 1.; },
                [&](double t) { return m.lid(t) + width; }, 0x362135, .013 + .006 * f);
        }
        strip(
            c, m, .04, .93, [&](double t) { return m.lid(t); }, [&](double t) { return m.lid(t) + 3.; },
            0x352238, .16);
        rgba(c, 0x633749, .102 * f);
        cairo_paint(c);
        auto softness = cairo_pattern_create_linear(m.x(.842), 0, m.x(1.), 0);
        stop(softness, 0., 0xd59e96, 0.);
        stop(softness, .68, 0xd59e96, .16);
        stop(softness, 1., 0xd49b93, .75);
        cairo_set_source(c, softness);
        cairo_paint(c);
        cairo_pattern_destroy(softness);
        cairo_restore(c);
    }
    auto band = [&](int rgb, double thick, double alpha, double shift, double x, double end) {
        auto arc = [&](double u) { return m.lid(u) + shift; };
        strip(
            c, m, x, end, [&](double u) { return arc(u) - m.ink(u) * thick; }, arc, rgb, alpha);
    };
    // Lower rim, wet light on the side facing the sun, sparse lower lashes.
    if (f < .985) {
        double strength = 1. - f;
        strip(
            c, m, .025, .778, [&](double u) { return m.floor(u) - .42; },
            [&](double u) { return m.floor(u) + 1.25 + sin(4.5 * u) * .75; }, 0x6b393b, .54 * strength);
        strip(
            c, m, .29, .78, [&](double u) { return m.floor(u) + .9; },
            [&](double u) { return m.floor(u) + 1.15 + 1.35 * sin((u - .29) / .49 * TAU * .5); },
            0xffc39d, .63 * strength);
        for (double t : {.182, .257, .319, .439, .53, .70}) {
            double len = 5.3 + 1.96 * sin(t * 39.);
            fibre(c, m.x(t), m.floor(t) + 1, -len * .89, 2.5 + len * .36, -1.5, 1.12, 0x522f38,
                  .58 * strength);
        }
        ellipse(c, m.x(.28), m.floor(.28) + .1, 3.8, .95, 0xffeed0, .68 * strength, .23);
    }
    // The skin fold follows part of the lid descent; the brow does not blink.
    auto fold = [&](double u) {
        double open = bez(m.high - 34., -91., -93., m.low - 39., u);
        return mix(open, bez(m.high - 22., 2., -11., m.low - 10., u), f);
    };
    auto arch = [&](double t) { return sin(t * TAU * .5); };
    strip(
        c, m, 0., 1., [&](double u) { return fold(u) - 3.7 * arch(u); },
        [&](double u) { return fold(u) + 3.6 * arch(u); }, 0x904c4b, .15 - .04 * f);
    strip(
        c, m, 0., 1., [&](double u) { return fold(u) - .81 * arch(u); },
        [&](double u) { return fold(u) + 1.18 * arch(u); }, 0x723a40, .67 - .26 * f);
    band(0x663034, 1.42, .22, .6, 0., 1.);
    band(0x312431, 1., .95, .9, 0., 1.);
    band(0x3d2c35, .64, .73, -2.35, 0., .86);
    band(0x251c25, .19, .86, .2, .01, .96);
    band(0x996558, .092, .47, -6.3, .23, .74);
    // Fan starts near the outer corner. Tips rotate past horizontal on closure.
    for (int i = 0; i < 9; ++i) {
        double at[] = {.007, .024, .048, .109, .185, .23, .341, .448, .677};
        double lengths[] = {31, 26, 21, 14, 32, 16, 17, 12, 7};
        double up[] = {-5, 0, 3, -1, 5, 7, 12, 10, 7};
        double widths[] = {6.3, 4.7, 4.5, 3.6, 2.9, 2.4, 2.5, 2.1, 1.4};
        double t = at[i];
        double x = m.x(t), y = m.lid(t) - m.ink(t) * .52;
        double h = mix(-up[i], 8. + 3. * cos(i), f);
        fibre(c, x, y, -lengths[i] * (1. - .59 * f), h, 4.35 - 4.7 * f, widths[i] * (1. - f * .28),
              0x2e2230, .89);
    }
    for (int h = 0; h < 5; h++) {
        double v = .10 + h * .116;
        strip(
            c, m, v, v + .37,
            [&](double u) { return m.lid(u) - m.ink(u) * (.53 + h * .112) - 2.8 * sin((u - v) * 11.); },
            [&](double u) { return m.lid(u) - m.ink(u) * (.53 + h * .112); }, 0x35242e, .81 - .38 * f);
    }
    // Finish the mass of hair at the outside corner with two overlapping tufts.
    fibre(c, m.x(.067), m.lid(.067) - 4., -19., 3.4, 1.7, 7.4, 0x3b2932, .75 * (1. - f * .43));
    fibre(c, m.x(.081), m.lid(.081) - 4.5, -26. + f * 10., 5.4 - f * 3., 1.8, 3.9, 0x302031, .81);
    fibre(c, m.x(.105), m.lid(.105) - 7.7, -22. + f * 5., 12. - f * 3., -1.8, 4.2, 0x3c2939, .68);
    for (double t : {.14, .236, .302, .472, .61, .72}) {
        double sc = sin(t * 8.) * 1.1;
        fibre(c, m.x(t), m.lid(t) - 4.5, -9. + sc, 6. + 4. * sin(t * 13.) + 1.8 * f, 1.35, 2.35,
              0x362432, ramp(f, .30, .67));
    }
    fibre(c, m.x(.107), m.lid(.107) - 1., -22., 10. - 2 * f, 1., 5.7, 0x4d3136, .64 * (1. - f));
    if (f > .48) {
        for (double t : {.21, .32, .427, .501, .564, .688, .76}) {
            fibre(c, m.x(t), m.lid(t) - 1.3, -3.9 + 1.5 * sin(59 * t), 9.6 - 3.6 * sin(t * 24), 1.9,
                  3.75, 0x352330, ramp(f, .48, .93));
        }
    }
    for (double u : {.44, .485, .538}) {
        ellipse(c, m.x(u), m.lid(u) - .48 * m.ink(u), u == .485 ? 3.9 : 1.5, u == .485 ? 1.43 : 1.,
                0xffd3ae, u == .485 ? .64 : .34, -.19);
    }
    cairo_restore(c);
    // Thin foreground strands stay in front of the eyelid throughout the blink.
    if (!r) {
        wisp(c, -83, -86, -82, -43, -79, 1, -65, 27, 0, 1.26, .66, 0xf9d5c8, 0x844c54);
        wisp(c, 11, -91, 17, -75, 22, -62, 31, -54, 0, 1.13, .67, 0xffdfc3, 0x9c6268);
    } else {
        wisp(c, -38, -89, -32, -80, -26, -67, -19, -57, 0, 1.19, .66, 0xe2b9b2, 0x774555);
        wisp(c, 4, -103, 20, -69, 39, -50, 61, -27, 0, 1.24, .66, 0xf3ccc1, 0x874a55);
        wisp(c, 14, -98, 32, -68, 49, -47, 77, -23, 0, 1.16, .54, 0xf9cec0, 0x774755);
    }
}
// Eyelids on the tilted head are already hand drawn. Replace only the iris
// under those lashes. The five different angles use individually fitted sockets.
void leanEye(C* c, auto& d, Gem g, int k) {
    double s = g.right ? -1. : 1.;
    double rot[] = {0, .01, .066, .129, .18, .17};
    double a = rot[k];
    cairo_save(c);
    cairo_rotate(c, -a);
    cairo_scale(c, s, 1.);
    double l = g.right ? -95. : -77., end = g.right ? 66. : 64.;
    double lo[] = {0, 51, 53, 53, 53, 54};
    double b = g.right ? 53. : lo[k];
    double start = g.right ? 9. + a * 115. : -a * 92.;
    double high = g.right ? -45. : -48.;
    double left = g.right ? high * 1.14 + 89 * a : high * 1.30 - 45 * a;
    double right = g.right ? high * 1.47 - 54 * a : high * 1.16 + 41 * a;
    double slope = (g.right ? -1. : 1.) * (g.right ? .045 + a * .88 : -.06 + a * .74);
    cairo_move_to(c, l, start);
    cairo_curve_to(c, l * .60, left, 34, right, end, -2 + s * a * 60.);
    cairo_curve_to(c, end + 3, 37, 58, b + 55 * slope, 34, b + 34 * slope);
    cairo_line_to(c, -36, b - 36 * slope);
    cairo_curve_to(c, l * .83, b - 40 * slope - 4, l * .96, 29, l, start);
    cairo_close_path(c);
    cairo_clip(c);
    auto color = cairo_pattern_create_linear(0, -50, 0, 55);
    stop(color, 0., 0x674a56);
    stop(color, .3, 0xb997a4);
    stop(color, .65, g.right ? 0xcaa8b0 : 0xdfb8b8);
    stop(color, 1., g.right ? 0xd9b4b4 : 0xe5c1bb);
    cairo_set_source(c, color);
    cairo_save(c);
    cairo_scale(c, 55., 61.);
    cairo_arc(c, 0, 0, 1, 0, TAU);
    cairo_fill(c);
    cairo_restore(c);
    cairo_scale(c, s, 1.);
    cairo_rotate(c, a);
    iris(c, d, g);
    auto sh = cairo_pattern_create_linear(0, -49, 0, -19);
    stop(sh, 0., 0x2b1e2f, .39);
    stop(sh, 1., 0x40273c, 0.);
    cairo_set_source(c, sh);
    cairo_paint(c);
    cairo_pattern_destroy(sh);
    cairo_restore(c);
}
// Detached brow sections behind the white fringe. Only the inner ends
// rise. The pale strands are holdouts, not painted over with the brow.
void brow(C* c, auto& d, bool r, double lift) {
    if (lift <= .001)
        return;
    double pivot = r ? 1149. : 729., height = r ? 219. : 232.;
    cairo_save(c);
    // Clip to unobstructed parts of the forehead on the search drawing.
    auto pane = [&](double a, double b, double slope) {
        cairo_move_to(c, a - 21 * slope, 187);
        cairo_line_to(c, b - 21 * slope, 187);
        cairo_line_to(c, b + 35 * slope, 243);
        cairo_line_to(c, a + 35 * slope, 243);
        cairo_close_path(c);
    };
    if (r) {
        pane(1051, 1085, .44);
        pane(1097, 1117, .41);
        pane(1117, 1125, .47);
    } else {
        pane(734, 790, .18);
        pane(798, 835, .17);
        pane(844, 858, .22);
    }
    cairo_clip(c);
    cairo_new_path(c);
    if (r) {
        cairo_move_to(c, 1045, 201);
        cairo_curve_to(c, 1070, 185, 1104, 193, 1131, 202);
        cairo_line_to(c, 1131, 222);
        cairo_curve_to(c, 1090, 212, 1068, 217, 1045, 221);
    } else {
        cairo_move_to(c, 730, 221);
        cairo_curve_to(c, 782, 198, 827, 183, 864, 207);
        cairo_line_to(c, 864, 220);
        cairo_curve_to(c, 822, 211, 789, 211, 730, 237);
    }
    cairo_close_path(c);
    cairo_clip(c);
    cairo_translate(c, pivot, height);
    cairo_rotate(c, (r ? 1. : -1.) * lift / (r ? 101. : 129.) * (r ? 1. : .73));
    cairo_translate(c, -pivot, -height);
    d.now.draw(c);
    cairo_restore(c);
}
template <class Portrait>
void play(C* c, Portrait& d, const studio::EyeAction& action, const std::vector<studio::Pair>& sockets,
          int frame, int k, double cheek = 0) {
    Pose q = action.at(frame);
    if (std::abs(q.x) > 27 || std::abs(q.y) > 19)
        throw std::runtime_error("Gaze outside calibrated socket");
    for (int side = 0; side < 2; ++side) {
        auto e = sockets.at(k)[side];
        Gem p = gaze(k, side, q, e);
        auto partial = action.at(frame - (side ? .145 : 0.));
        double level = side && q.lid < 1 ? partial.lid : q.lid;
        cairo_save(c);
        cairo_translate(c, e.x, e.y);
        cairo_rotate(c, e.roll);
        if (!k)
            openEye(c, d, p, Rim(side, level, cheek));
        else
            leanEye(c, d, p, k);
        cairo_restore(c);
        if (!k)
            brow(c, d, side, q.brow);
    }
}
} // namespace glance
