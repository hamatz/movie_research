#pragma once
#include "native/core/drawing.hpp"
#include <memory>
#include <stdexcept>

namespace studio {
// A drawing in its own coordinate system. The transparent margin travels
// with the drawing, never with the neighbouring exposure on the same sheet.
struct Cel {
    int w, h;
    std::unique_ptr<S, decltype(&cairo_surface_destroy)> image;
    Cel(int width, int height)
        : w(width), h(height),
          image(cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h), cairo_surface_destroy) {
        if (cairo_surface_status(image.get()))
            throw std::runtime_error("Invalid cel");
    }
    Cel(S* sheet, int x, int y, int width, int height) : Cel(width, height) {
        if (x < 0 || y < 0 || x + w > cairo_image_surface_get_width(sheet) ||
            y + h > cairo_image_surface_get_height(sheet))
            throw std::runtime_error("Cel outside sheet");
        C* c = cairo_create(image.get());
        cairo_set_source_surface(c, sheet, -x, -y);
        cairo_paint(c);
        cairo_destroy(c);
    }
    S* get() const { return image.get(); }
    void paint(C* c, double x = 0, double y = 0, double scale = 1, double alpha = 1) const {
        Layer l(c);
        cairo_translate(c, x, y);
        cairo_scale(c, scale, scale);
        cairo_set_source_surface(c, get(), 0, 0);
        cairo_pattern_set_filter(cairo_get_source(c),
                                 scale < .75 ? CAIRO_FILTER_GOOD : CAIRO_FILTER_BILINEAR);
        cairo_paint_with_alpha(c, alpha);
    }
    void anchor(C* c, double sx, double sy, double scale, double x, double y) const {
        paint(c, sx - scale * x, sy - scale * y, scale);
    }
    // Three box passes in each direction approximate a soft lens on the
    // premultiplied plate. Reuse the result for the duration of the cut.
    Cel defocus(int radius) const {
        if (radius < 1 || radius >= std::min(w, h))
            throw std::invalid_argument("Invalid focus");
        Cel temp(w, h), out(w, h);
        auto pass = [&](S* src, S* dest, bool vertical) {
            cairo_surface_flush(src);
            cairo_surface_flush(dest);
            auto from = cairo_image_surface_get_data(src), to = cairo_image_surface_get_data(dest);
            int count = vertical ? w : h, n = vertical ? h : w, step = vertical ? 4 * w : 4,
                line = vertical ? 4 : 4 * w;
            for (int i = 0; i < count; ++i) {
                int a[4] = {};
                auto add = [&](int k, int sign) {
                    auto p = from + i * line + clamp(k, 0, n - 1) * step;
                    for (int j = 0; j < 4; j++)
                        a[j] += sign * p[j];
                };
                for (int k = -radius; k <= radius; k++)
                    add(k, 1);
                for (int k = 0; k < n; k++) {
                    for (int j = 0; j < 4; j++)
                        to[i * line + k * step + j] = (a[j] + radius) / (2 * radius + 1);
                    add(k - radius, -1);
                    add(k + radius + 1, 1);
                }
            }
            cairo_surface_mark_dirty(dest);
        };
        for (int i = 0; i < 3; i++) {
            pass(i ? out.get() : get(), temp.get(), false);
            pass(temp.get(), out.get(), true);
        }
        return out;
    }
};

// Different drawings can have different scales and different points of
// support. Each exposure has its own local sole and a world-space foothold.
class ExposureSheet {
    struct Pose {
        int start;
        Cel cel;
        double px, py, sx, sy, scale;
    };
    std::vector<Pose> poses;

  public:
    ExposureSheet(const std::string& path, const std::map<string, S*>& sources) {
        std::ifstream input(path);
        std::string row;
        while (std::getline(input, row)) {
            if (row.empty() || row.front() == '#')
                continue;
            std::istringstream r(row);
            std::string sheet;
            int frame, x, y, w, h;
            double px, py, sx, sy, scale;
            if (!(r >> frame >> sheet >> x >> y >> w >> h >> px >> py >> sx >> sy >> scale) ||
                (!poses.empty() && frame <= poses.back().start) || px < x || px > x + w || py < y ||
                py > y + h || scale <= 0)
                throw std::runtime_error("Invalid exposure: " + row);
            poses.push_back({frame, Cel(sources.at(sheet), x, y, w, h), px - x, py - y, sx, sy, scale});
        }
        if (poses.empty())
            throw std::runtime_error("Empty sheet: " + path);
    }
    void draw(C* c, int frame) const {
        auto it = std::upper_bound(poses.begin(), poses.end(), frame,
                                   [](int n, const Pose& p) { return n < p.start; });
        if (it == poses.begin())
            throw std::out_of_range("Before first exposure");
        const auto& p = *std::prev(it);
        p.cel.anchor(c, p.sx, p.sy, p.scale, p.px, p.py);
    }
};
} // namespace studio
