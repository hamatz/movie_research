#pragma once
#include "posture.hpp"
// Two portrait sheets use the same jaw projection and lip brush. Only
// calibration of the hinge, silhouette and sampling points changes.
namespace ren {
struct Hinge {
    double x, y, tip, depth, rest, scale, slope, lower;
};
inline Hinge name(int k) {
    constexpr std::array<double, 9> x = {147, 147, 150, 151, 150, 151, 156, 156, 154};
    constexpr std::array<double, 9> y = {179, 179, 177, 184, 185, 188, 173, 175, 177};
    constexpr std::array<double, 9> tips = {260, 260, 259, 260, 264, 268, 249, 251, 253};
    return {x.at(k - 1), y.at(k - 1), tips.at(k - 1), 116., .086, .94, 1.94, .969};
}
inline Hinge declaration(int k) {
    constexpr std::array<double, 4> x = {127, 132, 158, 167};
    constexpr std::array<double, 4> y = {186, 179, 197, 196};
    constexpr std::array<double, 4> tips = {299, 297, 311, 312};
    return {x.at(k - 1), y.at(k - 1), tips.at(k - 1), 128., .19, .96, 1.63, 1.147};
}
template <class Portrait>
void articulate(C* c, Portrait& art, int k, Mark m, const Vowel& key, Hinge hinge, Acting acting = {}) {
    double px = hinge.x, py = hinge.y, h = hinge.tip - py;
    double depth = hinge.depth, drop = (key.jaw - hinge.rest) * m.w * hinge.scale;
    double theta = asin((h + drop) / hypot(h, depth)) - atan2(h, depth);
    double sn = sin(theta), cs = cos(theta);
    double bx = (k - 1) % 3 * 418, by = (k - 1) / 3 * 418;
    Raster source(art.art.s);
    // Read only this cel, including its edge transparency.
    auto sample = [&](double x, double y) {
        x = clamp(x, 2., 415.);
        y = clamp(y, 4., 414.);
        int i = int(x + bx), j = int(y + by);
        double fx = x + bx - i, fy = y + by - j;
        auto q = source.data + i + j * source.stride;
        auto ch = [&](int shift) {
            auto val = [&](Pixel a) { return double(a >> shift & 255); };
            return (val(q[0]) * (1 - fx) + val(q[1]) * fx) * (1 - fy) +
                   (val(q[source.stride]) * (1 - fx) + val(q[source.stride + 1]) * fx) * fy;
        };
        return std::make_pair(Raster::RGB{ch(16), ch(8), ch(0)}, ch(24));
    };
    // Only the lower face changes. Teeth and lip detail are drawn at final resolution.
    // Rasterize the entire cel in one pass, so AA coverage at the edge of
    // the jaw cannot create a bright rectangle across the shirt.
    constexpr int top = 9, left = 10, ww = 403, hh = 395, sub = 3;
    S* skin = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, ww * sub, hh * sub);
    Raster out(skin);
    for (int v = 0; v < out.h; v++)
        for (int u = 0; u < out.w; u++) {
            double x = left + (u + .5) / sub - .5, y = top + (v + .5) / sub - .5;
            double a = ramp(x, px - 9, m.x - 7) * ramp(x, m.x + 77, m.x + 44);
            double dx = x, dy = y;
            if (a > 0 && y > m.y - 6 && y < hinge.tip + 43)
                for (int iter = 0; iter < 3; iter++) {
                    double edge = hinge.tip + .36 * min(0., dx - m.x) - hinge.slope * max(0., dx - m.x);
                    double jaw = a * ramp(dy, m.y - 6, m.y + 35) * ramp(dy, edge + 43, edge + 12);
                    double z = depth * (.44 + .56 * ramp(dx, px, m.x - 8));
                    dx = x + jaw * .54 * ((dy - py) * sn + z * (1 - cs));
                    dy = y - jaw * (z * sn - (dy - py) * (1 - cs));
                }
            acting.sample(k, dx, dy);
            auto [p, alpha] = sample(dx, dy);
            double ex = (dx + .5 - m.x) / m.w, ey = (dy + .5 - m.y) / m.w;
            double region = ex * ex / (1.34 * 1.34) + ey * ey / (.71 * .71);
            double detail = (ex - .072) * (ex - .072) / .43 + (ey - .72) * (ey - .72) / .148;
            // Discard the painted glint on the former lip as well as the
            // crease. Only the new edge should catch the light when he speaks.
            double glint = (ex - .683) * (ex - .683) / .061 + (ey - .527) * (ey - .527) / .033;
            double weight = 1 - ramp(min({region, detail, glint}), .68, 1.);
            if (weight > 0) {
                auto above = sample(dx, m.y - .66 * m.w).first;
                auto below = sample(min(dx, m.x + .295 * m.w), m.y + hinge.lower * m.w).first;
                auto clean = above.mix(below, sat((ey + .66) / 1.807));
                clean = clean.mix(above, ramp(ex, .19, .9) * .78);
                p = p.mix(clean, weight);
            }
            out.data[v * out.stride + u] = ((Pixel(alpha + .5) & 255) << 24) | (p.pixel() & 0xffffff);
        }
    cairo_surface_mark_dirty(skin);
    cairo_save(c);
    cairo_translate(c, left, top);
    cairo_scale(c, 1. / sub, 1. / sub);
    cairo_set_source_surface(c, skin, 0, 0);
    cairo_paint(c);
    cairo_restore(c);
    cairo_surface_destroy(skin);
    cairo_save(c);
    cairo_translate(c, m.x, m.y);
    cairo_rotate(c, m.ang);
    cairo_scale(c, m.w, m.w);
    voice(c, key, acting.drawing);
    cairo_restore(c);
}

} // namespace ren
