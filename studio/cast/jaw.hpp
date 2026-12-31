#pragma once
// Per-actor jaw. Distances in the plane of the head are measured on its cel.
// Z points out of the page. The hinge through the ear sockets has a different
// yaw and depth for each angle. Jaw keys are projected travel at the tip,
// in mouth half-widths, independent of the space between the lips.
enum class Head { Call, Reply, Aoi, Small, Plea, Sorry };
using Pixel = uint32_t;
struct Jaw {
    double pivotX, pivotY, cx, cy, depth, yaw, nearY, farSlope, restX, restY, lipX, lipY;
};
Jaw shape(Head h, Mark m) {
    switch (h) {
    case Head::Call:
        return {350, 411, 588, 696, 342, .523, 505, -1.09, 0, 0, 1.48, .43};
    case Head::Reply:
        return {315, 519, 763, 881, 490, .461, 639, -1.41, 0, .093, 1.33, .64};
    case Head::Plea:
        return {408, 476, 798, 803, 442, .492, 555, -1.24, .01, .070, 1.31, .589};
    case Head::Sorry:
        return {1302, 534, 988, m.y + 134., 328, -.212, 607, -.88, 0., .047, 1.4, .505};
    case Head::Small:
        return {m.x + 75, m.y - 42, m.x + 6, m.y + 45, 88, -.221, m.y - 15, -.85, 0, .01, 1.34, .61};
    default:
        return {1287, 527, 1016, 817, 347, -.214, 625, -.8, .012, .04, 1.31, .43};
    }
}
#include "native/core/raster.hpp"
// Trace the back-lit rim on each drawing. A moving jaw progressively
// hides the sea and the far shoulder. Neither travels with the mandible.
template <size_t N> double profile(double y, int y0, const int (&x)[N]) {
    double u = clamp((y - y0) / 10., 0., N - 1.001);
    int i = int(u);
    return x[i] + (u - i) * (x[i + 1] - x[i]);
}
double matte(Head h, const Jaw& a, double x, double y) {
    double limit = 0;
    if (h == Head::Call) {
        static const int trace[] = {786, 781, 777, 771, 766, 760, 753, 746, 738, 730, 721, 711,
                                    700, 689, 678, 667, 658, 648, 640, 632, 624, 614, 593};
        limit = profile(y, 480, trace);
    } else if (h == Head::Plea) {
        static const int trace[] = {1023, 1020, 1017, 1014, 1010, 1007, 1003, 999, 995, 990, 984,
                                    978,  972,  965,  958,  950,  942,  933,  925, 916, 907, 899,
                                    890,  881,  873,  865,  857,  849,  842,  833, 817, 797};
        limit = profile(y, 500, trace);
    } else if (h == Head::Reply) {
        static const int trace[] = {1008, 1005, 1003, 1000, 998, 995, 992, 988, 985, 981, 977, 972, 968,
                                    963,  958,  952,  946,  940, 934, 927, 920, 912, 905, 897, 889, 881,
                                    873,  865,  857,  850,  842, 835, 828, 821, 815, 807, 798, 775};
        limit = profile(y, 510, trace);
    } else
        return 1.;
    double right = ramp(x - limit, 3.1, .23);
    double intoNeck = ramp(a.cx - x, 66., 155.);
    double below = y - a.cy - (h == Head::Reply ? .306 : .393) * min(0., x - a.cx);
    double bottom = ramp(below, 21 + 116 * intoNeck, 6 + 62 * intoNeck);
    return right * bottom;
}
// The hyoid region follows an envelope of the past six frames. Attraction
// to the throat is limited to the neck. The collar stays on the torso.
double throatTone(const Performance& sheet, int first, int n) {
    double y = 0;
    int d = 0;
    for (int k : {1, 2, 4, 4, 3, 2, 1})
        y += k * sheet.pose(max(first, n - d++)).v[2] / 17.;
    return y;
}
void lowerFace(C* c, Art& art, Mark m, int cell, Head h, const Beat& beat, double throat) {
    auto a = shape(h, m);
    bool small = h == Head::Small;
    double w = m.w, cs = cos(m.ang), sn = sin(m.ang), side = a.yaw > 0 ? 1 : -1;
    double dx = small ? (cell % 3) * art.w : 0, dy = small ? (cell / 3) * art.h : 0;
    double sy = small ? 1. : art.h / V, s = small ? .228 : 1.;
    double j = beat.v[2];
    double chin = a.cy - a.pivotY, R = hypot(chin, a.depth);
    double angle = asin((chin + j * w) / R) - atan2(chin, a.depth);
    double sa = sin(angle), ca = cos(angle), back = sin(a.yaw);
    auto jawline = [&](double x) {
        double tip = side * (x - a.cx), d = side * (a.cx - a.pivotX);
        if (tip > 0)
            return a.cy + tip * a.farSlope;
        double u = sat((x - a.pivotX) / (a.cx - a.pivotX));
        return a.nearY + (a.cy - a.nearY) * (u + .287 * u * (1 - u)) + min(0., d + tip);
    };
    double l = min(a.pivotX, a.cx - 3.76 * w) - .7 * w, r = max(a.pivotX, a.cx + 3.76 * w) + .7 * w;
    int left = max(0, int(l)), right = min(int(art.w), int(ceil(r)));
    int top = int((m.y - 1.78 * w) * sy), bottom = min(int(art.h), int((a.cy + 3.64 * w) * sy));
    int sub = small ? 3 : 1;
    S* film =
        cairo_image_surface_create(CAIRO_FORMAT_ARGB32, (right - left) * sub, (bottom - top) * sub);
    Raster source(art.s), out(film);
    for (int iy = 0; iy < out.h; iy++)
        for (int ix = 0; ix < out.w; ix++) {
            double x = left + (ix + .5) / sub, y = (top + (iy + .5) / sub) / sy;
            double u = (x - m.x) / w, v = (y - m.y) / w;
            double bound =
                ramp(x, l, l + .69 * w) * ramp(x, r, r - .69 * w) * ramp(y, top / sy, top / sy + .3 * w);
            double p = (x - a.pivotX) / (a.cx - a.pivotX);
            // From the ear to the chin and around the far side.
            double z = a.depth * (.16 + .84 * clamp(p, 0., 1.13));
            double edge = side * (x - a.cx) / w;
            double around = ramp(edge, 3.44, 1.41) * ramp(p, -.06, .34);
            double cheek = ramp(v, -1.04 + .32 * u * sn, .79);
            double root = bound * cheek * around;
            if (root < .00001 && fabs(u) > 1.61)
                continue;
            // Mandibular pitch and a small forward slide. Inverse projection,
            // iterated to locate the moving skin / throat boundary.
            double tx = x, ty = y, influence = 0;
            for (int pass = 0; pass < 3; pass++) {
                double fromEdge = ty - jawline(tx), height = ty - a.pivotY;
                double jaw = root * ramp(fromEdge, 2.57 * w, .19 * w);
                // The sunlit tip keeps its volume as it covers the near shoulder.
                double advance = (height * sa + z * (1 - ca) - w * .085 * j * j) * back;
                double descend = z * sa - height * (1 - ca);
                double tendon =
                    root * ramp(fromEdge, .05 * w, .72 * w) * ramp(fromEdge, 2.86 * w, 1.04 * w);
                double tension = throat * tendon;
                tx = x + jaw * advance - side * .113 * w * tension;
                ty = y - jaw * descend + w * .121 * tension;
                influence = jaw + tendon;
            }
            auto base = source.read(dx + tx, dy + ty * sy);
            double ex = ((tx - m.x) * cs + (ty - m.y) * sn) / w - a.restX,
                   ey = ((ty - m.y) * cs - (tx - m.x) * sn) / w - a.restY;
            double d = ex * ex / (a.lipX * a.lipX) + ey * ey / (a.lipY * a.lipY);
            if ((h == Head::Reply || h == Head::Plea)) {
                double xx = (ex - .11) / .63, yy = (ey - .688) / .257;
                d = min(d, xx * xx + yy * yy);
            }
            double blend = 1. - ramp(d, .69, 1.);
            if (blend > .0) {
                // Estimate the unmarked skin illumination above and below the
                // source lip. Keep the original colour gradient across the cheek.
                double up = -a.lipY - .02,
                       down = (h == Head::Reply || h == Head::Plea) ? 1.04 : a.lipY + .02;
                auto scan = [&](double l) {
                    double ox = m.x + w * ((ex + a.restX) * cs - (l + a.restY) * sn);
                    double oy = m.y + w * ((ex + a.restX) * sn + (l + a.restY) * cs);
                    return source.read(dx + ox, dy + oy * sy);
                };
                auto clean = scan(up).mix(scan(down), sat((ey - up) / (down - up)));
                if (h == Head::Call) {
                    // At the far corner the lower reference ray would cross
                    // the sunlit silhouette. Use the upper cheek on that side.
                    clean = clean.mix(scan(-.355), ramp(ex, .66, 1.034));
                }
                if ((h == Head::Reply || h == Head::Plea)) {
                    // Don't take a light reading from the far rim at the mouth corner.
                    if (ex > .15)
                        clean = clean.mix(scan(-.54), ramp(ex, .40, .845));
                    double fade = ramp(ex, .42, 1.13) * .57;
                    clean = clean.mix(h == Head::Reply ? Raster::RGB{210, 150, 131}
                                                       : Raster::RGB{220, 154, 132},
                                      fade);
                }
                base = base.mix(clean, blend);
            }
            // The underside of the jaw occludes the warm light on the neck.
            // Keep the line work and the golden rim in the source cel.
            double dd = ty - jawline(tx), submental = ramp(dd, 0, 8 * s) * ramp(dd, 85 * s, 7 * s);
            double lightMask = ramp(base.r, 59, 124) * ramp(base.g, 175, 124);
            double neck = submental * lightMask * ramp(side * (tx - a.pivotX) / w, .52, 1.75) *
                          ramp(side * (tx - a.cx) / w, .12, -1.43);
            if (neck > .001)
                base = base.mix({62, 29, 53}, neck * (j * .23 + throat * .061));
            double vis = matte(h, a, tx, ty) * max(max(blend, neck), ramp(influence, 0, .09));
            if (h == Head::Reply || h == Head::Plea || h == Head::Call) {
                // End the neck at the shirt opening; keep the painted collar
                // on the underlayer even where its contour disappears from view.
                double collar = ramp(base.r, 68, 126);
                double low = ramp(ty - a.cy - .364 * min(0., tx - a.cx), -7, 0);
                vis *= 1. - low * (1. - collar) * ramp(a.cx - tx, 234, 193);
            }
            if (vis > .001) {
                auto channel = [&](double d) { return Pixel(clamp(vis * d + .5, 0., 255.)); };
                out.data[iy * out.stride + ix] = (channel(255) << 24) | (channel(base.r) << 16) |
                                                 (channel(base.g) << 8) | channel(base.b);
            }
        }
    cairo_surface_mark_dirty(film);
    cairo_save(c);
    cairo_scale(c, 1, 1. / sy);
    cairo_translate(c, left, top);
    cairo_scale(c, 1. / sub, 1. / sub);
    cairo_set_source_surface(c, film, 0, 0);
    cairo_pattern_set_filter(cairo_get_source(c), CAIRO_FILTER_BILINEAR);
    cairo_paint(c);
    cairo_restore(c);
    cairo_surface_destroy(film);
}
