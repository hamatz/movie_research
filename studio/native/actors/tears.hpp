#pragma once
#include "native/actors/speech.hpp"

namespace studio::tears {
struct Point {
    double x, y;
};
struct Cue {
    int pool, spill, chin, release;
    double radius;
    double progress(double frame) const {
        // A drop gathers volume on the lid, accelerates across the cheek,
        // then slows as it catches on the jaw.
        double t = sat((frame - spill) / (chin - spill));
        return t * t * (2. - t);
    }
    void validate() const {
        if (!(pool < spill && spill < chin && chin < release && radius > 0 && std::isfinite(radius)))
            throw std::runtime_error("Invalid tear timing");
    }
};

// Two cubic arcs in cel space. The lower jaw travels independently of the eye.
struct Path {
    std::array<Point, 7> mark;
    Point at(double u, Point jaw) const {
        double t = sat(u) * 2;
        auto p = mark.data();
        if (t > 1) {
            p += 3;
            t -= 1;
        }
        double v = 1 - t;
        auto cubic = [&](double Point::*axis) {
            return v * v * v * (p[0].*axis) + 3 * t * v * v * (p[1].*axis) +
                   3 * t * t * v * (p[2].*axis) + t * t * t * (p[3].*axis);
        };
        double weight = ramp(u, .4, .94);
        return {cubic(&Point::x) + jaw.x * weight, cubic(&Point::y) + jaw.y * weight};
    }
};

// Gravity acts in the space of the upright torso from the instant of
// release. The current head inclination cannot steer an airborne bead.
inline Point airborne(Point origin, double seconds, double pixelsPerMeter, double breeze) {
    return {origin.x + breeze * seconds, origin.y + .5 * 9.81 * pixelsPerMeter * seconds * seconds};
}

inline void bead(C* c, Point p, double r, double length, double angle, double alpha, double light) {
    if (r < .12 || alpha <= 0)
        return;
    Layer local(c);
    cairo_translate(c, p.x, p.y);
    cairo_rotate(c, angle);
    cairo_scale(c, r, r * length);
    auto g = cairo_pattern_create_linear(-.31, -1, .41, .86);
    stop(g, 0, 0xfff8ea, .84 * alpha);
    stop(g, .23, 0xb4e4ff, .51 * alpha);
    stop(g, .57, 0x829fc6, .22 * alpha);
    stop(g, .77, 0xffffef, .47 * alpha);
    stop(g, 1, 0xe5ffff, .98 * alpha);
    cairo_set_source(c, g);
    cairo_arc(c, 0, 0, 1, 0, TAU);
    cairo_fill_preserve(c);
    cairo_pattern_destroy(g);
    stroke(c, 0x8d6064, .094, .60 * alpha);
    cairo_arc(c, 0, 0, .95, -.38, 2.36);
    stroke(c, 0xfffcef, .135, alpha * .9);
    ellipse(c, -.42, -.48, .265, .142, 0xffffff, alpha, -.79);
    ellipse(c, .34, .58, .25, .1, 0xffffec, .88 * alpha, -.6);
    ellipse(c, -.12, -.7, .081, .072, 0xffffff, alpha);
    soft(c, -.38, -.43, 2.6, 2.6, 0xffeed2, .32 * light * alpha);
}
inline void rivulet(C* c, const Path& path, double extent, Point jaw, double r, double alpha, double t) {
    if (extent < .001 || alpha < .001)
        return;
    Layer local(c);
    // One continuous silhouette prevents overlapping caps from printing
    // a chain of dots on the cheek. Offset along the local normal,
    // including where the stream turns to follow the jaw.
    auto edge = [&](double u, double side) {
        auto a = path.at(u - .003, jaw), b = path.at(u + .003, jaw), p = path.at(u, jaw);
        double dx = b.x - a.x, dy = b.y - a.y;
        double len = std::max(.01, std::hypot(dx, dy));
        double w =
            .70 + .18 * cos(21 * u + .4) + .09 * sin(42 * u) + .16 * ramp(u, extent - .081, extent);
        double d = side * r * w / len;
        return Point{p.x + d * dy, p.y - d * dx};
    };
    auto band = [&](double left, double right, int color, double opacity) {
        cairo_new_path(c);
        for (int i = 0; i <= 84; i++) {
            auto p = edge(i * extent / 84., left);
            cairo_line_to(c, p.x, p.y);
        }
        for (int i = 84; i >= 0; i--) {
            auto p = edge(i * extent / 84., right);
            cairo_line_to(c, p.x, p.y);
        }
        cairo_close_path(c);
        rgba(c, color, alpha * opacity);
        cairo_fill(c);
    };
    band(.22, .58, 0x984436, .235);
    band(-.46, .37, 0xc1ebff, .216);
    band(-.50, -.33, 0xfffff2, .59);
    band(.24, .35, 0xffedc7, .68);
    cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
    for (int i = 0; i < 10; i++) {
        double a = .019 + .097 * i + .021 * sin(7.94 * i + t * 1.72);
        double b = std::min(extent, a + .012 + .041 * (.5 + .5 * cos(5.1 * i + 1.79 * t)));
        if (b <= a)
            continue;
        double s = i % 3 == 1 ? .24 : -.29;
        auto p = edge(a, s), q = edge(b, s);
        cairo_move_to(c, p.x, p.y);
        cairo_line_to(c, q.x, q.y);
        stroke(c, 0xfffef5, r * (.094 + .065 * cos(i + 3 * t)), (.68 + .3 * sin(t * 4 + i)) * alpha);
        if (i % 3 == 2)
            ellipse(c, p.x, p.y, r * .129, r * .167, 0xffffff, alpha * .88);
    }
}

// Each shot can be rendered out of order. pose(frame) returns jaw travel
// in head space; attach(frame) applies just that frame's skull transform.
template <class Pose, class Attach>
void draw(C* c, const Path& path, const Cue& q, int frame, Pose pose, Attach attach, double pxPerMeter,
          double breeze) {
    if (frame < q.pool || frame > q.release + rate * 2)
        return;
    const double r = q.radius, t = frame / double(rate);
    double fill = ramp(frame, q.pool, q.spill), u = q.progress(frame);
    auto jaw = pose(frame);
    double hang = ramp(frame, q.chin, q.release);
    {
        Layer layer(c);
        attach(frame);
        auto p = path.at(u, jaw);
        rivulet(c, path, u, jaw, r, (.94 * (1 - ramp(frame, q.chin, q.release + rate * 2))) * fill, t);
        if (frame < q.release) {
            double bulb = r * (.58 + .21 * ramp(u, .06, .41) + .22 * hang) * std::sqrt(fill);
            double stretch = 1 + .68 * ramp(u, .01, .21) - .59 * ramp(u, .67, 1) + .31 * hang;
            if (hang > 0) {
                cairo_move_to(c, p.x, p.y - 2);
                cairo_rel_line_to(c, 0, r * 1.19 * hang);
                stroke(c, 0xe3f8ff, r * (1 - .65 * hang), .66);
            }
            p.y += r * (.39 + 1.24 * hang);
            double a = path.mark[6].x < path.mark[3].x ? 1 : -1;
            bead(c, p, bulb, stretch, .19 * a * sin(TAU * .5 * u), .94, .5 - .5 * cos(t * 13));
        }
    }
    if (frame >= q.release && frame <= q.release + rate) {
        // Transform the release point once into the actor's upright plane.
        auto origin = path.at(1, pose(q.release));
        origin.y += 1.63 * r;
        {
            Layer held(c);
            attach(q.release);
            cairo_user_to_device(c, &origin.x, &origin.y);
        }
        cairo_device_to_user(c, &origin.x, &origin.y);
        double dt = (frame - q.release) / double(rate);
        auto p = airborne(origin, dt, pxPerMeter, breeze);
        double stretch =
            1.09 + .35 * std::exp(-dt * 25) + std::min(1.1, 9.81 * pxPerMeter * dt / (rate * r * 7));
        bead(c, p, 1.04 * r, stretch, 0, .98, .77);
        if (dt > .04)
            bead(c, airborne(origin, dt - .04, pxPerMeter, breeze + 16), r * .29, 1.21, 0, .83, .51);
    }
}
} // namespace studio::tears
