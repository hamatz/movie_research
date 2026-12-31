#include "native/core/drawing.hpp"
#include "boards.hpp"
#include "lips.hpp"
#include "water.hpp"
void color(C* c, int rgb, double alpha = 1.) {
    rgba(c, rgb, alpha);
}
void finish(C* c, int fill, int edge, double w, double a = 1.) {
    rgba(c, fill, a);
    cairo_fill_preserve(c);
    rgba(c, edge, a);
    cairo_set_line_width(c, w);
    cairo_stroke(c);
}
void over(C* c, Surface* s) {
    cairo_set_source_surface(c, s, 0, 0);
    cairo_pattern_set_filter(cairo_get_source(c), CAIRO_FILTER_BILINEAR);
    cairo_paint(c);
}
#include "late.hpp"
void oldCell(C* c, Surface* s, int j, double f, double q, double blink, double t) {
    double za[] = {1, 1, 1.045, 1.07, 1.06, 1, 1.04, 1.035, 1.03, 1, 1.095, 1};
    double zb[] = {1.057, 1.055, 1.09, 1.01, 1.012, 1.115, 1.13, 1, 1.09, 1.086, 1., 1.10};
    double aim[] = {.5, .61, .44, .53, .60, .39, .46, .54, .48, .49, .61, .45};
    int cell = j % 6;
    double sx = (cell % 2) * 683 + 341.5, sy = (cell / 2) * 384 + 192;
    double z = za[j] + (.20 * f + .8 * fade(f)) * (zb[j] - za[j]), scale = W * z / 672;
    double dx = (aim[j] - .5) * 672 * (z - 1);
    cairo_save(c);
    cairo_translate(c, W * .5, H * .5);
    cairo_scale(c, scale, scale);
    cairo_translate(c, -sx - dx, -sy + 2 * (z - 1));
    over(c, s);
    clasp(c, j, f, t, za[j], aim[j], sx, sy);
    if (lines[frameNow].cut)
        memoryFace(c, s, j);
    else if (q >= 0)
        mouth(c, s, j, q);
    if (j == 1 || j == 4 || j == 5 || j == 8) {
        double x = j == 1 ? 623 : j == 4 ? 610 : j == 5 ? 334 : 402;
        double y = j == 1 ? 195 : j == 4 ? 115 : j == 5 ? 146 : 196;
        double first = W * za[j] / 672;
        cairo_translate(c, sx + (aim[j] - .5) * 672 * (za[j] - 1) + (x - W * .5) / first,
                        sy - 2 * (za[j] - 1) + (y - H * .5) / first);
        cairo_scale(c, 1 / (first * 1.5), 1 / (first * 1.5));
        expressions(c, j, f, blink);
    }
    cairo_restore(c);
    if (j == 6 || j == 7)
        rain(c, j, t);
    else {
        glints(c, j, t);
        motes(c, j, f, t);
    }
    if (j == 9)
        glow(c, 1068, 114, 862, .05 + .22 * fade(f));
}
struct Lip {
    double x, y, r, h, rot, sag, depth;
    int skin;
};
void lineMouth(C* c, int j, double q, double blink) {
    Lip a;
    switch (j) {
    case 0:
        a = {250, 152.5, 5.1, 4.1, .339, -.25, 2.8, 0xc3937d};
        break;
    case 3:
        a = {957, 594, 20.8, 17, .309, -.38, 12, 0xb98673};
        break;
    case 7:
        a = {1108.6, 253, 14.3, 10.7, -.237, -.18, 5.3, 0xcd998d};
        break;
    case 9:
        a = {967.5, 614.2, 26.1, 17.9, .110, -.6, 11.2, 0xc28f7f};
        break;
    case 10:
        a = {333, 1006.7, 16.8, 12, -.185, -.21, 8.7, 0xd09d92};
        break;
    case 15:
        a = {1105.1, 536.4, 19.3, 24.9, -.286, .9, 16.1, 0xc2968e};
        break;
    case 22:
        a = {367.4, 906.3, 19, 9.2, .26, .33, 3.4, 0xc79581};
        break;
    case 39:
        a = {1037, 632.6, 20.9, 13.6, .334, -.42, 8.8, 0xc28b78};
        break;
    default:
        return;
    }
    if (blink && j == 7) {
        lid(c, 1009, 187, -29, 21, -.28, 0xd7a48e, blink);
        lid(c, 1121, 146, 41, 22, -.155, 0xca9584, blink);
    }
    if (blink && j == 10) {
        lid(c, 283, 916, -20, 26, -.28, 0xe5b49b, blink);
        lid(c, 390, 878, 43, 27, -.225, 0xc99789, blink);
    }
    // A softly feathered, skin-coloured pad carries the drawn mouth poses.
    cairo_save(c);
    if (j == 3) {
        cairo_move_to(c, 910, 557);
        cairo_line_to(c, 995, 570);
        cairo_line_to(c, 981, 598);
        cairo_line_to(c, 965, 619);
        cairo_line_to(c, 911, 618);
        cairo_clip(c);
    }
    if (j == 39) {
        cairo_move_to(c, 980, 605);
        cairo_line_to(c, 1078, 605);
        cairo_line_to(c, 1057, 637);
        cairo_line_to(c, 1044, 646);
        cairo_line_to(c, 1036, 661);
        cairo_line_to(c, 980, 661);
        cairo_clip(c);
    }
    cairo_translate(c, a.x, a.y);
    cairo_rotate(c, a.rot);
    cairo_save(c);
    cairo_scale(c, a.r * 1.46, a.depth * 1.52);
    auto g = cairo_pattern_create_radial(0, 0, 0, 0, 0, 1);
    for (double d : {0., .79, 1.}) {
        cairo_pattern_add_color_stop_rgba(g, d, ((a.skin >> 16) & 255) / 255.,
                                          ((a.skin >> 8) & 255) / 255., (a.skin & 255) / 255.,
                                          d < .85 ? 1. : 0.);
    }
    cairo_set_source(c, g);
    dot(c, 0, 0, 1.05);
    cairo_pattern_destroy(g);
    cairo_restore(c);
    double w = a.r, h = a.h;
    if (q < .08)
        h = 0;
    else if (q < .38) {
        w *= .84;
        h *= .31;
    } else if (q < .72) {
        w *= .87;
        h *= .64;
    } else if (q == 2.) {
        w *= .59;
        h *= .88;
    } else if (q == 3.)
        h *= .34;
    else if (q == 4.) {
        w *= .48;
        h *= .51;
    } else if (q == 5.)
        h *= .70;
    if (j == 39)
        cairo_translate(c, a.r - w + 1, -.34);
    double k = a.sag * w * .29, up = k - h * .48, lo = k + h * .85;
    auto lips = [&] {
        cairo_move_to(c, -w, 0);
        cairo_curve_to(c, -.67 * w, up, .56 * w, up, w, 0);
        if (h > 0) {
            cairo_curve_to(c, .57 * w, lo, -.62 * w, lo, -w, 0);
            cairo_close_path(c);
        }
    };
    lips();
    if (h > 0) {
        cairo_save(c);
        rgba(c, 0x55252c);
        cairo_fill_preserve(c);
        cairo_clip(c);
        cairo_save(c);
        cairo_translate(c, -w * .09, lo * .78);
        cairo_scale(c, w * .87, h * .54);
        rgba(c, j == 15 ? 0xba6769 : 0xac6058);
        dot(c, 0, 0, 1.);
        cairo_restore(c);
        if (q != 2. && q != 4. && h > 6.2) {
            cairo_move_to(c, -.86 * w, -h);
            cairo_line_to(c, .90 * w, -h);
            cairo_line_to(c, .9 * w, .02 * h);
            cairo_curve_to(c, .43 * w, up + .235 * h, -.54 * w, up + .235 * h, -.86 * w, .02 * h);
            rgba(c, 0xffeee1, .94);
            cairo_fill(c);
        }
        cairo_restore(c);
        lips();
    }
    cairo_set_line_width(c, clamp(a.r * .066, .79, 1.46));
    cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
    rgba(c, 0x57302e, .94);
    cairo_stroke(c);
    cairo_restore(c);
}
// White gull. Bank slightly away as it glides, with two short beats, bent
// elbows, ragged primary-feather tips and an independently stabilised head.
void gull(C* c, double f) {
    double t = f * 6.94;
    double beat = sin(6.83 * t) * (.17 + .83 * pow(sin(t * 1.069 + .8), 4));
    double x = W * (-.08 + 1.14 * f), y = H * (.391 - .115 * f + .029 * sin(t * 1.24)) - .94 * beat;
    cairo_save(c);
    cairo_translate(c, x, y);
    cairo_rotate(c, -.045 + .038 * cos(t * 1.3));
    double z = .784 + .16 * sin(f * 3.14);
    cairo_scale(c, z, z);
    auto wing = [&](int side) {
        double k = -29 * beat + side * (6 + 5.8 * sin(t * 1.5)) + 5;
        double d = side == 1 ? -1 : 1;
        cairo_move_to(c, 4, 0);
        cairo_curve_to(c, 7, -10 + k * .4, 6 + 12 * d, -18 + k * .65, 4 + 18 * d, -19 + k * .71);
        cairo_line_to(c, -16 + 5 * d, -26 + k);
        for (int p = 0; p < 4; ++p) {
            cairo_rel_line_to(c, -5, -1.7);
            cairo_rel_line_to(c, 2.1, 2.85);
        }
        cairo_curve_to(c, -7 + 6 * d, -12 + k, 4 + 12 * d, -13 + k * .67, -11, 1);
        finish(c, side == 1 ? 0xd2e2f5 : 0xfffdf0, 0x7398be, .69);
        cairo_move_to(c, -11 + 3 * d, -26 + k);
        cairo_rel_line_to(c, -17, -4);
        cairo_rel_line_to(c, 8, 6);
        rgba(c, 0x617d99);
        cairo_fill(c);
    };
    wing(1);
    cairo_move_to(c, -28, -.5);
    cairo_curve_to(c, -14, -.8, -1, -4, 9, -2.3);
    cairo_curve_to(c, 15, -8.4, 19, -5.3, 21, -2.5);
    cairo_line_to(c, 26, -1);
    cairo_curve_to(c, 14, -2, 4, 5, -6, 4);
    cairo_line_to(c, -28, 1.3);
    finish(c, 0xfffdf1, 0x638cb5, .82);
    rgba(c, 0x364a5f);
    dot(c, 16, -3.84, .85);
    wing(-1);
    cairo_restore(c);
}
// Water, wind and spray are driven by beachTime. The warmer light particles
// are deliberately driven by the uninterrupted dialogue clock.
int main(int argc, char** argv) {
    if (argc != 4)
        return 1;
    readScore(argv[3]);
    int first = atoi(argv[1]), end = atoi(argv[2]);
    std::mt19937 rng(3711);
    std::uniform_real_distribution<double> un(0., 1.);
    for (int i = 0; i < 490; i++)
        seeds.push_back({un(rng), un(rng), un(rng), un(rng), un(rng), un(rng)});
    Surface* sheets[7];
    int k = 0;
    for (auto name : {"boards/arrival.png", "boards/return.png", "boards/blue.png", "boards/recall.png",
                      "boards/shore.png", "boards/memory.png", "boards/continuity.png"}) {
        auto s = cairo_image_surface_create_from_png(name);
        if (cairo_surface_status(s))
            return 2;
        sheets[k++] = s;
    }
    auto screen = cairo_image_surface_create(CAIRO_FORMAT_RGB24, W, H);
    std::ifstream frames("scores/timeline.tsv");
    int n, j;
    double f, q, flare, blink, t, z, ax, ay;
    int done = 0;
    while (frames >> n >> j >> f >> q >> flare >> blink >> t >> z >> ax >> ay) {
        frameNow = n < 846 ? n : n + 126;
        if (frameNow < first || frameNow >= end)
            continue;
        C* c = cairo_create(screen);
        auto s = sheets[j / 6];
        if (j >= 24 && j < 36) {
            oldCell(c, s, j - 24, f, q, blink, t);
        } else {
            int k = j % 6;
            double w = cairo_image_surface_get_width(s) / 2., h = cairo_image_surface_get_height(s) / 3.;
            double scale = H * z / (h - 7.);
            double dx = (ax - .5) * (1. - 1. / z) * (h - 7) * 16. / 9.;
            double dy = (ay - .5) * (1. - 1. / z) * (h - 7);
            cairo_save(c);
            cairo_translate(c, W * .5, H * .5);
            cairo_scale(c, scale, scale);
            cairo_translate(c, -w * (k % 2 + .5) - dx, -h * (k / 2 + .5) - dy);
            over(c, s);
            if (lines[frameNow].cut)
                farewell(c, j);
            else
                lineMouth(c, j, q, blink);
            if (j == 36) {
                // Flecks of lit quartz just under the two nearer fingertips.
                // Their brightness travels as the hand loses opacity.
                cairo_save(c);
                cairo_set_operator(c, CAIRO_OPERATOR_ADD);
                double light = .15 + .85 * fade((f - .08) / .8);
                for (int id = 0; id < 86; id++) {
                    auto p = seeds[id];
                    double x = 212 + p.b * 213;
                    double y = (id % 2 ? 205 : 259) - .315 * x + 20 * (p.e - .5);
                    if (id % 2 == 0 && x < 264)
                        y += 31;
                    double alpha = light * (.21 + .44 * pow(sin(p.d * 26 + t * 2), 2));
                    glow(c, x, y, 4 + 8 * p.c, alpha);
                    rgba(c, 0xffdd80, alpha);
                    dot(c, x, y, .6 + p.a * 1.25);
                }
                glow(c, 243, 197, 103, light * .29);
                cairo_restore(c);
            }
            if (j == 39) {
                double u = std::max(0., (f - .49) * 3.66);
                double p = 947 - 5 * u, y = 714 + 179 * u * u;
                if (y < 765) {
                    rgba(c, 0xfff9ed, .64);
                    dot(c, p, y, 2.1);
                    glow(c, p, y, 10, .63);
                }
            }
            cairo_restore(c);
            sea(c, j, beachTime(t));
            if (j == 20)
                rain(c, 6, t);
            if (j == 19) {
                cairo_save(c);
                cairo_set_operator(c, CAIRO_OPERATOR_ADD);
                glow(c, 1116, 148, 185, .46 * pow(sin(7 * t), 2));
                cairo_restore(c);
            }
            timeLock(c, screen, t);
            embers(c, j, t);
            if (j == 17)
                gull(c, f);
            if (j == 12)
                glow(c, 856, 299, 70, .47 * pow(sin(f * 3.1416), 6));
            if (j == 13)
                glow(c, 1101, 387, 222, .14 + .04 * sin(t * 2.1));
            if (j == 11)
                glow(c, 653, 256, 234, .23 + .07 * sin(t * 2.3));
        }
        if (flare > 0.) {
            rgba(c, j < 24 ? 0xfff5de : 0xfff9e1, flare);
            cairo_paint(c);
        }
        cairo_destroy(c);
        cairo_surface_flush(screen);
        if (fwrite(cairo_image_surface_get_data(screen), 1, W * H * 4, stdout) != W * H * 4)
            return 3;
        done++;
    }
    for (auto s : sheets)
        cairo_surface_destroy(s);
    cairo_surface_destroy(screen);
    return done == end - first ? 0 : 4;
}
