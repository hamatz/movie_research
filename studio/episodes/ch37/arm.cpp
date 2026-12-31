#include "field.hpp"
#include "water.hpp"
#include "native/actors/hand.hpp"
#include "cast/ren/sleeve.hpp"
void passThrough(C* c, S* arm, const Pose& p) {
    const double n = p.k.f, depth = p.k.v[9];
    bool second = n >= 194;
    if (depth > 0) {
        auto raw = pixels(arm);
        for (int y = 370; y < NY; y++) {
            double edge = edgeAt(y);
            for (int x = int(edge) - 72; x < NX; x++) {
                int k = NX * y + x;
                auto q = raw[k];
                if (!(q >> 24))
                    continue;
                double a = ch(q, 24) / 255., u = x - edge;
                double sub = ramp(u, -8, second ? 141 : 221);
                double line = exp(-(u * u) / 85), band = exp(-pow((u - 26.) / 51, 2));
                double hide =
                    ramp(depth, 0, .8) * ramp(u, -15., 6.) * .39 + depth * sub * (second ? .606 : .497);
                double gain = (.34 * band + .41 * line + .12 * sub) * depth;
                double vis = 1 - hide;
                auto light = [&](int shift, int d) {
                    double v = ch(q, shift);
                    return vis * (v + gain * (a * d - v));
                };
                raw[k] = argb(255 * a * vis, light(16, 255), light(8, 219), light(0, 157));
            }
        }
        cairo_surface_mark_dirty(arm);
    }
    cairo_save(c);
    overlay(c, arm);
    auto joint = p.project({0, 885, height(0, 885, -1)});
    glow(c, joint.x, joint.y, 22, .24);
    if (depth > 0) {
        cairo_set_operator(c, CAIRO_OPERATOR_ADD);
        for (int i = 0; i < 4; ++i) {
            Pt q = p.tip(i);
            double x = edgeAt(q.y), h = depth * ramp(q.x - x, -33, 61) * ramp(q.x - x, 441., 100.);
            glow(c, x + 12, q.y, 95, .20 * h);
            shine(c, x + 5, q.y, .59 * h, 1.59);
        }
    }
    // Short trails are anchored on the cloth, never dragged by the fingers.
    for (int i = 0; i < 49; i++) {
        auto a = seeds[152 + i];
        double birth = (second ? 200 : 152) + a.c * (second ? 11 : 18);
        double u = (n - birth) / (14 + 19 * a.d);
        if (u <= 0 || u >= 1)
            continue;
        double y0 = 553 + a.e * 269;
        double x = edgeAt(y0) + 99 * a.a - 34 + u * (a.b - .49) * 222;
        double y = y0 - 254 * u - 111 * u * u;
        double h = sin(u * TAU * .5) * (.44 + .39 * a.d), r = .9 + 2.2 * a.f;
        glow(c, x, y, 8 * r, .69 * h);
        ellipse(c, x, y, r, r, 0xffeabc, h);
    }
    cairo_restore(c);
}
void approach(C* c, Art& girl, S* arm, const Pose& p) {
    double n = p.k.f, t = (n - 128) / 24.;
    cairo_save(c);
    direction::frameShot(c, n);
    girl.draw(c);
    sparkle(c, t, 8, 585, 512, 338, .56);
    double sw = sin(t * 2.84 + .6);
    wisp(c, 730, -7, 452, 46, 306, 454, 617, 517, sw * 34, 1.98, .82);
    wisp(c, 689, -6, 448, 149, 523, 671, 745, 677, 22 * sin(t * 3.14), 1.55, .82);
    wisp(c, 825, 297, 699, 472, 762, 820, 921, 755, 22 * sin(3.48 * t + 2), 1.78, .82);
    wisp(c, 1032, 57, 1393, 63, 1517, 368, 1683, 222, 37 * sin(t * 3.2), 1.46, .64, 0xffeed5, 0x80556e);
    shine(c, 1060, 172, .74 * pow(.5 + .5 * sw, 3), 1.53);
    glow(c, 452, 487, 267, .13 + .06 * sw);
    passThrough(c, arm, p);
    cairo_restore(c);
}

void hold(C* c, Art& art, int n) {
    studio::Layer field(c);
    direction::frameShot(c, n);
    art.draw(c);
}
void lightAfter(C* c, int n) {
    const double t = n / 24.;
    if (n < 218)
        embers(c, 2, t);
    else if (n >= 441 && n < 514) {
        cairo_save(c);
        cairo_set_operator(c, CAIRO_OPERATOR_ADD);
        for (int i = 0; i < 10; i++) {
            auto p = seeds[i + 33];
            double u = wrap(p.b + .159 * (t - 18.375), 1.);
            double x = 1126 + 144 * p.d - 105 * u + 39 * sin(u * 5 + 6 * p.a);
            double y = 792 - 904 * u;
            double h = ramp(u, 0, .21) * ramp(u, 1, .68) * (.48 + .29 * p.e), r = 1.33 + 3.7 * p.a;
            glow(c, x, y, 10 * r, h * .83);
            ellipse(c, x, y, r, r, 0xffc46e, h);
            glow(c, 1116, 489, 125 + 75 * p.d, h * .14 * ramp(fabs(y - 489), 229, 17));
        }
        cairo_restore(c);
    } else if (n >= 644) {
        cairo_save(c);
        cairo_translate(c, -136, 9);
        embers(c, 2, t);
        cairo_restore(c);
    }
}
int main(int argc, char** argv) {
    if (argc < 3)
        return 2;
    Script timing(argc > 3 ? argv[3] : "scores/arm.tsv");
    Art shoulder("sets/opening_shoulder.png"), model("ren/hands_model.png"),
        sand("sets/opening_sand.png");
    std::mt19937 rng(3711);
    std::uniform_real_distribution<double> un(0, 1);
    for (int i = 0; i < 490; i++)
        seeds.push_back({un(rng), un(rng), un(rng), un(rng), un(rng), un(rng)});
    SurfaceHand hand(model.s);
    bool cel = argc > 4;
    S* arm = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, NX, NY);
    S* screen = cairo_image_surface_create(CAIRO_FORMAT_RGB24, NX, NY);
    S* dst = cairo_image_surface_create(cel ? CAIRO_FORMAT_ARGB32 : CAIRO_FORMAT_RGB24, W, H);
    for (int n = atoi(argv[1]); n < atoi(argv[2]); ++n) {
        double t = n / 24.;
        C* c = cairo_create(screen);
        cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
        cairo_set_line_join(c, CAIRO_LINE_JOIN_ROUND);
        if (n >= 128 && n < 218) {
            Pose p(timing.at(n));
            p.scale = .396;
            drawArm(arm, hand, p);
            if (!cel)
                approach(c, shoulder, arm, p);
        } else if (cel)
            return 9;
        else if (n >= 441 && n < 514)
            hold(c, sand, n);
        else if (n >= 644 && n < 741)
            hold(c, shoulder, n);
        else
            return 5;
        if (cairo_status(c))
            return 3;
        cairo_destroy(c);
        cairo_surface_flush(screen);
        C* d = cairo_create(dst);
        cairo_save(d);
        cairo_scale(d, W / F, H / V);
        cairo_set_source_surface(d, cel ? arm : screen, 0, 0);
        cairo_pattern_set_filter(cairo_get_source(d), CAIRO_FILTER_BEST);
        cairo_pattern_set_extend(cairo_get_source(d), CAIRO_EXTEND_PAD);
        cairo_set_operator(d, CAIRO_OPERATOR_SOURCE);
        cairo_paint(d);
        cairo_restore(d);
        if (!cel) {
            timeLock(d, dst, t);
            lightAfter(d, n);
        }
        if (cairo_status(d))
            return 6;
        cairo_destroy(d);
        cairo_surface_flush(dst);
        if (cel) {
            auto path = std::string(argv[4]) + "/hand-" + std::to_string(n) + ".png";
            if (std::ifstream(path) || cairo_surface_write_to_png(dst, path.c_str()))
                return 7;
        } else if (fwrite(pixels(dst), 1, W * H * 4, stdout) != W * H * 4)
            return 4;
    }
    cairo_surface_destroy(screen);
    cairo_surface_destroy(dst);
    cairo_surface_destroy(arm);
}
