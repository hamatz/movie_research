#pragma once
#include "native/core/drawing.hpp"
using Pixel = uint32_t;
struct Raster {
    Pixel* data;
    int stride, w, h;
    Raster(S* img) {
        cairo_surface_flush(img);
        data = (Pixel*)cairo_image_surface_get_data(img);
        stride = cairo_image_surface_get_stride(img) / 4;
        w = cairo_image_surface_get_width(img);
        h = cairo_image_surface_get_height(img);
    }
    struct RGB {
        double r, g, b;
        RGB mix(const RGB& u, double k) const {
            return {r + (u.r - r) * k, g + (u.g - g) * k, b + (u.b - b) * k};
        }
        Pixel pixel() const {
            auto q = [](double x) { return uint32_t(clamp(x + .5, 0., 255.)); };
            return 0xff000000 | (q(r) << 16) | (q(g) << 8) | q(b);
        }
    };
    RGB read(double x, double y) const {
        x = clamp(x - .5, 0., w - 1.001);
        y = clamp(y - .5, 0., h - 1.001);
        auto p = data + int(y) * stride + int(x);
        double s = x - int(x), t = y - int(y);
        auto val = [&](int i) {
            auto ch = [i](Pixel p) { return double((p >> i) & 255); };
            return (1 - t) * (ch(p[0]) * (1 - s) + ch(p[1]) * s) +
                   t * (ch(p[stride]) * (1 - s) + ch(p[stride + 1]) * s);
        };
        return {val(16), val(8), val(0)};
    }
};
