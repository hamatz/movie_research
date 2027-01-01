#pragma once
#include "native/core/cel.hpp"
#include <numbers>

namespace studio {

// A section through the base of the skull in drawing coordinates. Different
// columns can meet a high collar, a low neckline or a raised hand. The two
// contours bound the part of the neck that bends between the bones.
class Neck {
    double px, py;
    Track<2> limits;
    static Track<2> read(std::istream& stream, const string& label, double& x, double& y) {
        string line;
        while (std::getline(stream, line)) {
            std::istringstream row(line);
            row >> std::ws;
            if (row.eof() || row.peek() == '#')
                continue;
            if (row >> x >> y && std::isfinite(x) && std::isfinite(y))
                return Track<2>(stream, label);
            break;
        }
        throw std::runtime_error("Invalid neck pivot: " + label);
    }
    Neck(std::ifstream f, const string& file) : limits(read(f, file, px, py)) {}

  public:
    explicit Neck(const string& file) : Neck(std::ifstream(file), file) {}
    struct Section {
        double skull, collar;
        double weight(double y) const { return ramp(y, collar, skull); }
    };
    Section at(double x) const {
        auto [a, b] = limits.sample(x);
        if (b <= a)
            throw std::runtime_error("Neck contours must not cross");
        return {a, b};
    }
    double x() const { return px; }
    double y() const { return py; }
};

// A rigid head, an articulated neck and a fixed torso. Use the inverse
// rotation once, at output resolution, to avoid resampling the eyes twice.
class HeadTilt {
    const Neck& neck;
    double angle, cs, sn;

  public:
    HeadTilt(const Neck& link, double degrees)
        : neck(link), angle(degrees * std::numbers::pi / 180.), cs(std::cos(angle)),
          sn(std::sin(angle)) {}
    const Neck& joint() const { return neck; }
    void place(C* c) const {
        cairo_translate(c, neck.x(), neck.y());
        cairo_rotate(c, angle);
        cairo_translate(c, -neck.x(), -neck.y());
    }
    void paint(C* c, const Cel& actor) const {
        cairo_matrix_t m;
        cairo_get_matrix(c, &m);
        if (m.xy != 0 || m.yx != 0 || m.xx <= 0 || m.yy <= 0)
            throw std::runtime_error("Place the torso before rotating the head");
        auto screen = cairo_get_target(c);
        Cel fg(cairo_image_surface_get_width(screen), cairo_image_surface_get_height(screen));
        cairo_surface_flush(actor.get());
        auto src = cairo_image_surface_get_data(actor.get());
        auto dst = cairo_image_surface_get_data(fg.get());
        // The actor and camera scales are constant within the exposure.
        // Cache the vertical section of the rig for each output column.
        struct Column {
            double x;
            Neck::Section bounds;
        };
        std::vector<Column> cols;
        cols.reserve(fg.w);
        for (int i = 0; i < fg.w; ++i) {
            double x = (i + .5 - m.x0) / m.xx;
            cols.push_back({x, neck.at(x)});
        }
        for (int j = 0; j < fg.h; ++j) {
            double y = (j + .5 - m.y0) / m.yy;
            for (int i = 0; i < fg.w; ++i) {
                auto [x, bounds] = cols[i];
                double u = x, v = y;
                if (y < bounds.collar) {
                    double a = cs, b = sn;
                    if (y > bounds.skull) {
                        double theta = angle * bounds.weight(y);
                        a = std::cos(theta);
                        b = std::sin(theta);
                    }
                    double dx = x - neck.x(), dy = y - neck.y();
                    u = neck.x() + a * dx + b * dy;
                    v = neck.y() - b * dx + a * dy;
                }
                u -= .5;
                v -= .5;
                if (u < 0 || u >= actor.w - 1 || v < 0 || v >= actor.h - 1)
                    continue;
                auto out = dst + 4 * (j * fg.w + i);
                auto p = src + 4 * (int(v) * actor.w + int(u));
                double du = u - int(u), dv = v - int(v);
                for (int k = 0; k < 4; ++k) {
                    double upper = p[k] + du * (p[k + 4] - p[k]);
                    double lower =
                        p[k + 4 * actor.w] + du * (p[k + 4 * actor.w + 4] - p[k + 4 * actor.w]);
                    out[k] = static_cast<unsigned char>(upper + dv * (lower - upper) + .5);
                }
            }
        }
        cairo_surface_mark_dirty(fg.get());
        Layer device(c);
        cairo_identity_matrix(c);
        fg.paint(c);
    }
};
} // namespace studio
