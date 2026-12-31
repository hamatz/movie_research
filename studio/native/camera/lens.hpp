#pragma once
#include "native/core/track.hpp"
#include <cairo.h>

namespace studio {
struct Lens {
    double zoom, x, y;

    void apply(cairo_t* c) const {
        if (!(zoom > 0))
            throw std::runtime_error("Camera zoom must be positive");
        cairo_translate(c, x, y);
        cairo_scale(c, zoom, zoom);
        cairo_translate(c, -x, -y);
    }
};

class Camera {
    Track<3> path;

  public:
    explicit Camera(const std::string& file) : path(file) {}
    Lens at(double local_frame) const {
        auto [zoom, x, y] = path.sample(local_frame);
        return {zoom, x, y};
    }
};

// Enclose actor-only transforms in a scope so background and effects cannot
// inherit a pose. A camera movement, in contrast, belongs to the entire shot.
class Layer {
    cairo_t* context;

  public:
    explicit Layer(cairo_t* c) : context(c) { cairo_save(c); }
    Layer(const Layer&) = delete;
    Layer& operator=(const Layer&) = delete;
    ~Layer() { cairo_restore(context); }
};
} // namespace studio
