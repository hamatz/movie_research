#pragma once
#include "native/actors/teeth.hpp"
// Local anchor of the ear, mouth and chin in the first shot. The upper
// arch stays with the cheek, the lower arch and chin articulate under it.
struct Vowel {
    int n;
    double w, h, j;
};
struct Cues {
    std::vector<Vowel> keys;
    Cues(const char* file) {
        std::ifstream f(file);
        std::string line;
        while (std::getline(f, line)) {
            if (line.empty() || line[0] == '#')
                continue;
            std::istringstream s(line);
            Vowel k;
            if (!(s >> k.n >> k.w >> k.h >> k.j) || k.w < 12 || k.w > 28 || k.h < 0 || k.h > 15 ||
                k.j < 0 || k.j > 8 || (!keys.empty() && keys.back().n >= k.n))
                exit(20);
            keys.push_back(k);
        }
        if (keys.size() < 2)
            exit(21);
    }
    Vowel at(int n) const {
        if (n < keys.front().n || n > keys.back().n)
            throw std::out_of_range("Whisper cue");
        size_t i = 1;
        while (keys[i].n < n)
            i++;
        auto a = keys[i - 1], b = keys[i];
        double r = ramp(n, a.n, b.n);
        return {n, a.w + r * (b.w - a.w), a.h + r * (b.h - a.h), a.j + r * (b.j - a.j)};
    }
};
using Pixel = uint32_t;
#include "native/core/raster.hpp"
void jaw(C* c, Art& cel, double j) {
    S* patch = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 186, 140);
    Raster src(cel.s), out(patch);
    const double a = j / 131., u = sin(a), v = cos(a) - 1.;
    for (int r = 0; r < out.h; r++)
        for (int col = 0; col < out.w; col++) {
            double x = 486.5 + col, y = 239.5 + r;
            // Lower incisors and point of chin turn together. The bite is
            // independent of the nose, neck, collar, and the nearby horizon.
            double line = 248 + 34 * ramp(x, 505, 613);
            double skin =
                ramp(y, line, line + 31) * ramp(x, 492, 547) * ramp(x, 661, 635) * ramp(y, 376, 358);
            if (skin == 0)
                continue;
            double dx = skin * (.69 * (v * (x - 506) + u * (y - 213)));
            double dy = skin * (v * (y - 213) - u * (x - 506));
            out.data[r * out.stride + col] = src.read(x + dx, (y + dy) * cel.h / V).pixel();
        }
    cairo_surface_mark_dirty(patch);
    cairo_save(c);
    cairo_set_source_surface(c, patch, 486, 239);
    cairo_paint(c);
    cairo_restore(c);
    cairo_surface_destroy(patch);
}
void voice(C* c, Art& cel, Vowel k, bool registered) {
    if (k.h < .01)
        return;
    cairo_save(c);
    // Lower jaw rotates on the near ear and covers the shirt/sky behind
    // it. The lip narrows toward the profile and opens to the contour.
    jaw(c, cel, k.j);
    // Restore the cheek in a small ellipse which cannot cover the highlighted
    // contour above the corner.
    cairo_save(c);
    cairo_translate(c, 619, 295.4);
    cairo_rotate(c, .33);
    cairo_scale(c, 15, 6.4);
    auto p = cairo_pattern_create_radial(0, 0, 0, 0, 0, 1);
    stop(p, 0, 0xc88d77);
    stop(p, .74, 0xc88d77, .98);
    stop(p, 1, 0xc88d77, 0.);
    cairo_set_source(c, p);
    dot(c, 0, 0, 1);
    cairo_pattern_destroy(p);
    cairo_restore(c);
    double h = k.h, w = k.w, oo = ramp(w, 20, 15), g = ramp(h, 0, 5);
    cairo_translate(c, 633.2, 299.8);
    cairo_rotate(c, .321);

    cairo_move_to(c, -w, .6);
    cairo_curve_to(c, -.76 * w, -.52 - .12 * h, -.52 * w, -.51 - .32 * h, -3, -.22 * h);
    cairo_curve_to(c, 0, -.17 * h, .88 * oo, .07 * h, -.45, .21 * h);
    cairo_curve_to(c, -.94, .47 * h, -2, .74 * h, -3.7, .72 * h);
    cairo_curve_to(c, -.51 * w, .61 * h, -.8 * w, .48 * h, -w, .6);
    cairo_close_path(c);
    auto slit = cairo_copy_path(c);
    rgba(c, 0x4b242b);
    cairo_fill_preserve(c);
    cairo_save(c);
    cairo_clip(c);
    ellipse(c, -w * .47, h * .72, w * .47, .39 * h, 0xb75c64, .88);
    if (registered) {
        cairo_save(c);
        cairo_translate(c, -11, 0);
        cairo_scale(c, 11, 11);
        arch::Maxilla row(c, k.n);
        cairo_restore(c);
        row.enamel(c, h / 11., .152 * g * (1. - oo));
    } else if (oo < .92) {
        cairo_move_to(c, -w, -9);
        cairo_line_to(c, 2, -9);
        cairo_line_to(c, 2, -.026 * h);
        cairo_curve_to(c, -.16 * w, -.02 * h, -.48 * w, -.117 * h, -w, .116 * h);
        cairo_close_path(c);
        rgba(c, 0xf3cabc, .82 * g * (1 - oo));
        cairo_fill(c);
    }

    cairo_restore(c);
    cairo_append_path(c, slit);
    cairo_path_destroy(slit);
    stroke(c, 0x532e37, 1.28, .94);
    ellipse(c, -w, .52, 1.06, .88, 0x5e2b30, .84);
    ellipse(c, -6.45, .72 * h + 1.32, 1.96, .51, 0xffd7b3, .78 * g);
    cairo_restore(c);
}
