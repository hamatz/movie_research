#pragma once
#include <cairo.h>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <vector>
#include <sstream>
#include <fstream>
#include <string>
#include <algorithm>
// In the neutral local plane (half of the resting mouth width = 1), before
// the lip, jaw and vowel transforms. One exposure per actual head drawing.
namespace arch {
struct Key {
    int first, last, cut;
    double centre, angle, edge, roll;
};
inline Key locate(int n) {
    static const auto list = [] {
        std::ifstream f(std::getenv("STUDIO_TEETH") ? std::getenv("STUDIO_TEETH") : "scores/teeth.tsv");
        std::string row;
        std::vector<Key> items;
        while (std::getline(f, row)) {
            if (row.empty() || row[0] == '#')
                continue;
            Key k;
            std::istringstream ss(row);
            if (!(ss >> k.first >> k.last >> k.cut >> k.centre >> k.angle >> k.edge >> k.roll) ||
                k.centre * k.angle <= 0 || std::abs(k.centre) > 1 || std::abs(k.angle) > 85 ||
                k.first >= k.last || (!items.empty() && items.back().last > k.first))
                std::exit(81);
            items.push_back(k);
        }
        if (items.empty())
            std::exit(82);
        return items;
    }();
    for (auto& k : list)
        if (k.first <= n && n < k.last)
            return k;
    fprintf(stderr, "Missing head at %d\n", n);
    std::exit(83);
}
inline double ease(double x) {
    x = std::clamp(x, 0., 1.);
    return x * x * (3. - 2. * x);
}
struct Maxilla {
    int n;
    Key k;
    cairo_matrix_t head;
    double s, yaw;
    Maxilla(cairo_t* c, int frame, int drawing = -1)
        : n(frame), k(locate(drawing < 0 ? n : drawing)), s(k.angle > 0 ? 1. : -1.),
          yaw(std::abs(k.angle) * .01745329251994) {
        cairo_get_matrix(c, &head);
    }
    // The projection centre belongs to the head, independent of lip rounding.
    // With the near corner held, the far side of the bow is foreshortened.
    double bow(double width, double opening, double round) const {
        return std::clamp(k.centre * .535, -.35, .35) * width * ease(opening / .24) * (1 - .54 * round);
    }
    double purse(double round, double gap) const {
        return k.centre * (.037 + .33 * round) * ease(gap / .255);
    }
    // The mouth aperture is already the clip. Restore the skull transform
    // without disturbing it. t=0 is the contact of the two central incisors.
    void enamel(cairo_t* c, double gap, double exposure, double lower = 0., double jaw = 0.,
                double innerFloor = 0.) const {
        if (gap < .025 || exposure < .005)
            return;
        cairo_save(c);
        cairo_set_matrix(c, &head);
        double w = std::hypot(head.xx, head.yx);
        const double relief = std::clamp((w - 8.) / 36., .08, 1.);
        const double visibility = ease((gap - .036) / .155) * ease((exposure - .008) / .136);
        // Orthographic projection of the dental arcade. Only use the visible
        // branch up to its tangent; the far canine falls behind the incisors.
        double a = 1.215 * std::cos(yaw), b = 1.074 * std::sin(yaw);
        double far = std::atan2(a, b);
        auto proj = [&](double t) { return a * std::sin(t) - b * (1. - std::cos(t)); };
        double front = k.centre, high = k.edge;
        auto trace = std::getenv("STUDIO_TEETH_LOG");
        if (trace) {
            auto fp = fopen(trace, "a");
            if (!fp)
                std::exit(89);
            double cx = front, cy = high;
            cairo_matrix_transform_point(&head, &cx, &cy);
            double factor = 1280. / cairo_image_surface_get_width(cairo_get_target(c));
            double px = 0, py = 0;
            cairo_user_to_device(c, &px, &py);
            fprintf(fp, "%d\t%d\t%d\t%.4f\t%.4f\t%.5f\t%.5f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\n", n, k.cut,
                    k.first, cx * factor, cy * factor, front, high, k.angle, px * factor, py * factor,
                    w * factor, visibility);
            fclose(fp);
        }
        // The lower edge is a fixed curve on the upper jaw. A single slight
        // break in the reflected light suggests two incisors at close range.
        auto shell = [&](double centre, double base, bool low) {
            cairo_translate(c, centre, base);
            cairo_rotate(c, k.roll);
            cairo_scale(c, s, low ? -1. : 1.);
            cairo_new_path(c);
            double t0 = -1.59;
            cairo_move_to(c, proj(t0), -2.);
            for (int i = 0; i <= 106; i++) {
                double t = i <= 72 ? t0 * (1. - i / 72.) : far * (i - 72) / 34.;
                double x = proj(t);
                double d = 1 - std::cos(t);
                double bevel = std::exp(-std::abs(t) * 85.) * (.006 + .010 * relief);
                double y =
                    -(.144 + .064 * ease((yaw - .56) / .67)) * d - .009 * t - .077 * d * d - bevel;
                cairo_line_to(c, x, y);
            }
            cairo_line_to(c, proj(far), -2.);
            cairo_close_path(c);
            auto shade = cairo_pattern_create_linear(proj(t0), 0, proj(far), 0);
            auto color = [&](double t, int rgb, double alpha) {
                double u = (proj(t) - proj(t0)) / (proj(far) - proj(t0));
                cairo_pattern_add_color_stop_rgba(shade, u, (rgb >> 16) / 255.,
                                                  ((rgb >> 8) & 255) / 255., (rgb & 255) / 255.,
                                                  alpha * visibility * (low ? .57 : 1.));
            };
            color(t0, 0x572830, 0);
            color(-1.18, 0x753e46, .23);
            color(-.86, 0xbd8077, .68);
            color(-.56, 0xe6b5a7, .89);
            color(-.33, 0xf4d6c5, .967);
            color(-.129, 0xffead9, 1.);
            color(-.019, 0xffefdb, 1.);
            color(0, 0xf9dfcf, 1.);
            color(.083 * far, 0xffecdb, 1.);
            color(.39 * far, 0xf8d8ca, .96);
            color(.76 * far, 0xb4766d, .59);
            color(far, 0x66363a, 0.);
            cairo_set_source(c, shade);
            cairo_fill(c);
            cairo_pattern_destroy(shade);
        };
        if (visibility > .00001) {
            cairo_save(c);
            shell(front, high, false);
            cairo_restore(c);
            if (lower > .043) {
                // Only the mandibular row follows the hinge of the jaw.
                double y = std::max(high + .023 + .59 * jaw, innerFloor - gap * lower);
                cairo_save(c);
                shell(front - s * .095 * jaw, y, true);
                cairo_restore(c);
            }
        }
        cairo_restore(c);
    }
};
} // namespace arch
