#pragma once
#include "native/actors/speech.hpp"
#include "native/core/cel.hpp"

namespace coast {
using namespace studio;
class Sea {
    Cel day, blur;
    std::vector<Seed> waves;

    static void tint(C* c, double t) {
        // Reveal the blue of the water from the horizon to the near shore.
        auto target = cairo_get_target(c);
        cairo_surface_flush(target);
        auto src = cairo_image_surface_get_data(target);
        int stride = cairo_image_surface_get_stride(target);
        for (int y = 0; y < H; y++) {
            double depth = ramp(y, 187, 663), sky = ramp(y, 205, 143);
            double cool = ramp(t, 1.06 + depth * .35, 2.24 + depth * .36);
            double warm = ramp(t, .06, 1.57);
            double exposure = .48 + .51 * warm;
            double line = exp(-pow((y - 188.) / 62., 2));
            double red = 18 + warm * (4 + 39 * line) + 9 * sky;
            double green = 26 + warm * 16;
            double blue = 51 + 7 * sky;
            for (int x = 0; x < W; x++) {
                auto p = src + stride * y + 4 * x;
                double l = (p[0] * .19 + p[1] * .6 + p[2] * .21) * exposure;
                auto shade = [&](double value, double light) {
                    return static_cast<unsigned char>(clamp(std::lerp(light, value, cool), 0., 255.));
                };
                p[2] = shade(p[2], red + l * 1.02);
                p[1] = shade(p[1], green + .936 * l);
                p[0] = shade(p[0], blue + .831 * l);
            }
        }
        cairo_surface_mark_dirty(target);
    }
    void glitter(C* c, double t) const {
        Layer l(c);
        cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
        // Perspective projection from a cliff. Two short crossing waves
        // turn the normals towards and away from the rising sun.
        double dawn = 1 - ramp(t, 1.2, 3.3);
        for (auto p : waves) {
            double d = .025 + .98 * p.a * p.a;
            double z = 1 / d;
            double x = 1157 + (p.b + p.c - 1) * (385 + 312 * d);
            if (p.f < .37)
                x = 185 + 1110 * p.b;
            double y = 193 + 530 * d;
            if (x < 985 && y < 214 + (850 - x) * .069)
                continue;
            double a = 1.37 * z + .031 * x - 3.08 * t + TAU * p.e;
            double b = .072 * x - 1.94 * z + 4.4 * t;
            double v = sin(a) + .56 * sin(b);
            double spec = ramp(v, .64, 1.48);
            if (spec < .01)
                continue;
            double u = x + (3 * v + 8 * sin(b)) * d;
            y += d * (2.85 * cos(a) + .88 * sin(b));
            double energy = (p.f < .37 ? .28 : .92) * spec * ramp(t, .05 + d * 1.26, .62 + d * 1.42);
            double length = (.3 + d) * (.4 + 8 * p.d) * (.48 + spec);
            double height = (.33 + .81 * d) * (.43 + p.e);
            cairo_move_to(c, u - length, y);
            cairo_rel_line_to(c, length * 1.35, height * .62);
            cairo_rel_line_to(c, length * .86, -height * .78);
            stroke(c, dawn > .65 ? 0xffdfa6 : 0xf4ffff, height, energy);
            if (spec > .81 && p.e > .58 && p.f > .47) {
                ellipse(c, u, y, 1.9 * height, height, 0xffffff, energy);
                soft(c, u, y, (8 + 9 * d) * spec, (2 + 3 * d) * spec, 0xfffee9, energy * .39);
            }
        }
        double sun = 1 - ramp(t, 1.83, 3.42);
        soft(c, 1150, 194, 724, 125, 0xffc37d, sun * .58);
        soft(c, 1150, 188, 421, 14, 0xffecc8, sun * .65);
        double y = 191 - 21 * ramp(t, -.6, 2.65);
        glow(c, 1154, y, 420, sun * .93 + .14);
        if (sun > 0) {
            soft(c, 1154, y, 123, 119, 0xfff5c2, sun * .91);
            ellipse(c, 1154, y, 15, 15, 0xfff9e8, sun);
        }
    }

  public:
    explicit Sea(const Art& source) : day(source.s, 0, 0, source.w, source.h), blur(day.defocus(13)) {
        std::mt19937 gen(9037);
        std::uniform_real_distribution<double> draw(0, 1);
        for (int i = 0; i < 3620; i++)
            waves.push_back({draw(gen), draw(gen), draw(gen), draw(gen), draw(gen), draw(gen)});
    }

    void vista(C* c, double t) const {
        day.paint(c, -2, -2, (W + 6.) / day.w);
        if (t < 3.5)
            tint(c, t);
        glitter(c, t);
    }

    void background(C* c, double t, bool fromLeft, bool hands) const {
        Layer l(c);
        // The reverse angles share the lighting direction of the two
        // drawings. Bokeh is in world coordinates, independent of the actor.
        if (fromLeft) {
            cairo_translate(c, W, 0);
            cairo_scale(c, -1, 1);
        }
        double scale = hands ? 1.28 : 1.493;
        double y = hands ? -466 : -34;
        blur.paint(c, W + 18 - blur.w * scale, y, scale);
        double horizon = 250 * scale + y;
        soft(c, 1107, horizon - 108, 1210, 738, 0xf6fbff, .28);
        soft(c, 1207, horizon, 696, 299, 0xfff5d4, .36);
        for (int i = 0; i < 192; i++) {
            auto p = waves[i];
            double v = .5 + .5 * sin(t * (1.07 + 1.47 * p.d) + TAU * p.b);
            double x = 941 + (p.a + p.c - 1.) * 616 + 6 * sin(t * .74 + 7 * p.d);
            double dy = (H - horizon) * p.e;
            double y0 = horizon + dy + 3 * v;
            double r = (3 + p.d * 17) * (.66 + .74 * p.e);
            double a = (.032 + .26 * v * v) * ramp(dy, 0, 62);
            if (i % 6 == 0)
                soft(c, x, y0, r * 3, r * 2.36, 0xfff7e1, a * 1.21);
            else {
                ellipse(c, x, y0, r, r * .9, 0xf6fffe, a);
                ellipse(c, x, y0 - r * .42, r * .65, r * .33, 0xfffdf0, a * .41);
            }
        }
    }
};
} // namespace coast
