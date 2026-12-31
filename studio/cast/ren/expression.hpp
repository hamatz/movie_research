#pragma once
#include "native/actors/gesture.hpp"
bool opaqueArea(const Raster& src, double x, double y) {
    int u = int(x), v = int(y);
    if (u < 2 || v < 4 || u + 2 >= src.w || v + 4 >= src.h)
        return false;
    for (int j = -4; j <= 4; j += 2)
        for (int i = -2; i <= 2; i += 2)
            if ((src.data[(v + j) * src.stride + u + i] >> 24) < 255)
                return false;
    return true;
}
// Eye sockets are registered on the same character plates as the mandible.
// The lid moves across the iris. The pupil follows its own short gaze cue,
// and the brow contracts at its medial end. All timings are on the 24 fps clock.
struct Socket {
    double x, y, wide, top, low, slope, bx, by;
};
struct Look {
    double upper, lower, brow, dx, dy;
};

void eyesRen(C* c, Art& art, Head h, const studio::Gesture<5>& action, int localFrame, int f) {
    const bool protectEdges = h != Head::Reply;
    Socket near, far;
    if (h == Head::Call) {
        near = {603, 379, 80, 32, 25, .21, 661, 329};
        far = {777, 409, 51, 31, 23, .19, 793, 352};
    } else if (h == Head::Reply) {
        near = {655, 316, 128, 61, 46, .035, 759, 202};
        far = {956, 368, 78, 50, 41, .23, 963, 247};
    } else {
        near = {738, 349, 111, 40, 35, .107, 827, 270};
        far = {991, 393, 68, 32, 31, .16, 1018, 311};
    }
    Raster source(art.s);
    for (int k = 0; k < 2; k++) {
        Socket e = k ? far : near;
        double sc = (h == Head::Call ? .71 : 1.) * (k ? .71 : 1.);
        const auto [upper, lower, browDelta, ox, oy] = action.sample(localFrame - k * .22);
        Look pose{upper, lower, browDelta, ox, oy};
        double up = pose.upper * sc, lo = pose.lower * sc;
        int x0 = e.x - e.wide * 1.75, x1 = e.bx + e.wide * 1.07, y0 = e.by - 69 * sc,
            y1 = e.y + e.low + 70 * sc;
        S* cel = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, x1 - x0, y1 - y0);
        Raster out(cel);
        for (int iy = 0; iy < out.h; iy++)
            for (int ix = 0; ix < out.w; ix++) {
                double x = x0 + ix + .5, y = y0 + iy + .5;
                double vx = x - e.x, vy = y - e.y - e.slope * vx;
                double u = vx / e.wide + (k ? 0. : .18);
                double top = -e.top + e.top * u * u * (k ? .92 : .54), bot = e.low - .24 * e.low * u * u;
                double close = ramp(fabs(u), k ? 1.04 : 1.09, .08);
                double brow =
                    ramp(fabs((x - e.bx) / e.wide), .916, .19) * ramp(fabs(y - e.by) / sc, 58., 12.);
                // Lid strips roll over the eyeball without moving the lower
                // tear line with a gaze shift. Anchor both corners at the skin.
                double hi = top + min(0., up) * close * .32, low = bot - lo * close * .37;
                double above =
                    ramp(vy, hi - 41 * sc, hi - 10 * sc) * ramp(vy, hi + 36 * sc, hi + 4 * sc);
                double below =
                    ramp(vy, low - 16 * sc, low - 3 * sc) * ramp(vy, low + 44 * sc, low + 10 * sc);
                double iris = ramp(fabs(vx), 67 * sc, 46 * sc) * ramp(vy, hi + 1 * sc, hi + 22 * sc) *
                              ramp(vy, low - 1 * sc, low - 17 * sc);
                double dx = iris * pose.dx * sc;
                double dy = iris * pose.dy * sc + close * (up * above - lo * below) +
                            sc * pose.brow * brow * (1. - .72 * above * close);
                if (fabs(dx) + fabs(dy) < .005)
                    continue;
                if (protectEdges && !opaqueArea(source, x - dx, (y - dy) * art.h / V))
                    continue;
                auto pixel = source.read(x - dx, (y - dy) * art.h / V);
                double shade = ramp(up, 0., 16.) * ramp(vy, hi + 31 * sc, hi + 2 * sc) * iris;
                out.data[iy * out.stride + ix] = pixel.mix({51, 25, 47}, .19 * shade).pixel();
            }
        cairo_surface_mark_dirty(cel);
        cairo_save(c);
        cairo_set_source_surface(c, cel, x0, y0);
        cairo_paint(c);
        cairo_restore(c);
        cairo_surface_destroy(cel);
        double pulse = .5 + .5 * cos(f * .44 + k * 2);
        shine(c, e.x + pose.dx * sc + 24 * sc, e.y - 17 * sc + pose.dy * sc, .17 + .21 * pulse,
              sc * .78);
    }
}
