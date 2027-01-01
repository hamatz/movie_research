#pragma once
#include "native/actors/gesture.hpp"
#include <cairo.h>
#include <numbers>

namespace studio {
// Displacement of a registered point on the skull, in the shot's coordinate
// system. The collar can follow later in the local space of the portrait.
struct Posture {
    double x{}, y{}, zoom{1}, roll{}, shoulderX{}, shoulderY{}, effort{};

    void place(cairo_t* c, double x0, double y0, double size, double u, double v) const {
        cairo_translate(c, x0 + x, y0 + y);
        cairo_rotate(c, roll * std::numbers::pi / 180.);
        cairo_scale(c, size * zoom, size * zoom);
        cairo_translate(c, -u, -v);
    }
};

class UpperBody {
    Gesture<7> beats;

  public:
    explicit UpperBody(const std::string& path) : beats(path) {}
    Posture at(int frame) const {
        auto [x, y, z, roll, sx, sy, effort] = beats.sample(frame);
        if (z <= -1 || std::abs(effort) > 1)
            throw std::runtime_error("Invalid portrait size or expression");
        return {x, y, 1 + z, roll, sx, sy, effort};
    }
};
} // namespace studio
