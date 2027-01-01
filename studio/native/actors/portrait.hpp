#pragma once
#include "native/core/cel.hpp"
#include "native/actors/look.hpp"
#include "native/actors/neck.hpp"
#include "native/actors/posture.hpp"
#include "native/actors/speech.hpp"
#include <cstring>

namespace studio {
// Registration in local cel pixels, independent of framing. Positive yaw
// points screen right. The iris is independent of the corners of the eye.
struct SocketDrawing {
    double x, y, angle, w, upper, lower, pupilX, pupilY, radius;
};
struct Portrait {
    int actor;
    double mx, my, tilt, r, paintedWidth, chinX, chinY, yaw;
    std::vector<SocketDrawing> eyes;
    Cel neutral;
    std::vector<Cel> lids;
    static unsigned char* pixels(S* image) {
        cairo_surface_flush(image);
        return cairo_image_surface_get_data(image);
    }
    static void sample(unsigned char* to, const unsigned char* base, int w, int h, double x, double y) {
        x = clamp(x, 0., w - 1.00001);
        y = clamp(y, 0., h - 1.00001);
        auto p = base + (int(y) * w + int(x)) * 4;
        double u = x - int(x), v = y - int(y);
        for (int i = 0; i < 4; i++) {
            auto top = p[i] * (1 - u) + p[i + 4] * u;
            auto bottom = p[i + w * 4] * (1 - u) + p[i + 4 + w * 4] * u;
            to[i] = static_cast<unsigned char>(.5 + (1 - v) * top + v * bottom);
        }
    }

    // Restore skin along the normal to the drawn lips once. Preserve both
    // the silhouette of a profile and the texture above the upper lip.
    void registerMouth() {
        auto p = pixels(neutral.get());
        int w = neutral.w, h = neutral.h;
        auto clean = Cel(neutral.get(), 0, 0, w, h);
        auto from = pixels(clean.get());
        double sn = sin(tilt), cs = cos(tilt);
        // Large close-ups can carry a painted highlight below the resting
        // line. Sample beyond it so it cannot bleed through the open mouth.
        double lower = std::min(std::max(13., r * .42), h - my - 1.);
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                double u = (x - mx) * cs + (y - my) * sn, v = (y - my) * cs - (x - mx) * sn;
                double alpha = ramp(std::abs(u), paintedWidth + 4, paintedWidth + .3) *
                               ramp(std::abs(v) * (v > 0 ? 13. / lower : 1.), 12.5, 8.);
                auto out = p + 4 * (y * w + x);
                if (alpha <= 0 || out[3] < 250)
                    continue;
                unsigned char a[4], b[4];
                sample(a, from, w, h, mx + cs * u + sn * 12, my + sn * u - cs * 12);
                sample(b, from, w, h, mx + cs * u - sn * lower, my + sn * u + cs * lower);
                if (a[3] < 251 || a[0] < 60)
                    std::memcpy(a, from + 4 * (w * int(my - 11) + int(mx)), 4);
                if (b[3] < 251 || b[0] < 60)
                    std::memcpy(b, from + 4 * (w * int(my + lower) + int(mx - 4)), 4);
                double t = sat((v + 12) / (12 + lower));
                for (int i = 0; i < 3; i++)
                    out[i] = std::lerp(out[i], std::lerp(a[i], b[i], t), alpha);
            }
        cairo_surface_mark_dirty(neutral.get());
    }

    void articulate(Cel& out, const Posture& post, const Sound& speech, const HeadTilt* head) const {
        int w = out.w, h = out.h;
        auto p = pixels(out.get()), from = pixels(neutral.get());
        double turn = yaw * TAU / 360.;
        double depth = 5.6 * r;
        double hingeY = my - 2.7 * r, hingeX = chinX - 6.5 * r * std::sin(turn);
        double distance = chinY - hingeY;
        double angle = asin(clamp((distance + speech.jaw * r) / hypot(distance, depth), -1., 1.)) -
                       atan2(distance, depth);
        double cs = cos(angle), sn = sin(angle);
        std::vector<Neck::Section> bounds;
        if (head) {
            bounds.reserve(w);
            for (int x = 0; x < w; ++x)
                bounds.push_back(head->joint().at(x + .5));
        }
        for (int y = std::max(0, int(my - r)); y < h; y++) {
            double shoulder = ramp(y, chinY - 5, chinY + 135);
            double sx = post.shoulderX * shoulder, sy = post.shoulderY * shoulder;
            double lower =
                ramp(y, my - .69 * r, my + 1.65 * r) * ramp(y, chinY + 3.6 * r, chinY + .1 * r);
            for (int x = 0; x < w; x++) {
                double dx = 0, dy = 0;
                if (lower > 0 && angle > .00001) {
                    double reach =
                        std::min(1., std::abs(x - hingeX) / std::max(2 * r, std::abs(chinX - hingeX)));
                    double z = depth * (.61 + .39 * reach);
                    double amount = lower * ramp(std::abs(x - chinX), 5.1 * r, 1.45 * r);
                    if (head)
                        amount *= bounds[x].weight(y + .5);
                    dx = (z * (cs - 1) - (y - hingeY) * sn) * std::sin(turn) * amount;
                    dy = ((y - hingeY) * (cs - 1) + z * sn) * amount;
                }
                if (std::abs(sx + dx) + std::abs(sy + dy) > .005)
                    sample(p + 4 * (y * w + x), from, w, h, x - dx - sx, y - dy - sy);
            }
        }
        cairo_surface_mark_dirty(out.get());
    }

    void eye(Cel& out, const SocketDrawing& e, const Look& look) const {
        double w = e.w, a = e.upper, b = e.lower, lid = look.lid;
        double cs = cos(e.angle), sn = sin(e.angle);
        auto p = pixels(out.get()), from = pixels(neutral.get());
        for (int y = std::max(0, int(e.y - w - 4)); y < std::min(out.h, int(e.y + w + 4)); y++) {
            for (int x = std::max(0, int(e.x - w - 4)); x < std::min(out.w, int(e.x + w + 4)); x++) {
                double u = (cs * (x - e.x) + sn * (y - e.y)) / w;
                double v = cs * (y - e.y) - sn * (x - e.x);
                double shape = 1 - u * u;
                double dist = hypot(x - e.pupilX, y - e.pupilY);
                double m = ramp(dist, e.radius * 1.64, e.radius * .93) *
                           ramp(v, -a * shape, -a * shape + 4) * ramp(v, b * shape + 1, b * shape - 3) *
                           ramp(std::abs(u), 1., .81);
                if (m > 0.)
                    sample(p + 4 * (y * out.w + x), from, out.w, out.h, x - look.x * m, y - look.y * m);
            }
        }
        // Eyelid drawings are registered to the skull. The outer feather
        // lies on unchanged skin or hair, outside the moving lid.
        if (lid > .18 && !lids.empty()) {
            auto& plate = lids.at(lid > .77 ? 1 : 0);
            auto src = pixels(plate.get());
            double rx = 1.36 * w + 13, ry = 1.50 * std::max(a, b) + 13;
            int extent = int(std::ceil(std::max(rx, ry)));
            for (int y = std::max(0, int(e.y) - extent); y < std::min(out.h, int(e.y) + extent + 1); y++)
                for (int x = std::max(0, int(e.x) - extent); x < std::min(out.w, int(e.x) + extent + 1);
                     x++) {
                    double u = (cs * (x - e.x) + sn * (y - e.y)) / rx;
                    double v = (cs * (y - e.y) - sn * (x - e.x)) / ry;
                    double alpha = ramp(u * u + v * v, 1., .51);
                    int offset = 4 * (y * out.w + x);
                    for (int k = 0; k < 4; k++)
                        p[offset + k] = std::lerp(p[offset + k], src[offset + k], alpha);
                }
        }
        cairo_surface_mark_dirty(out.get());
        if (lid < .18) {
            C* c = cairo_create(out.get());
            cairo_translate(c, e.x, e.y);
            cairo_rotate(c, e.angle);
            double dx = e.pupilX + look.x - e.x, dy = e.pupilY + look.y - e.y;
            soft(c, cs * dx + sn * dy, cs * dy - sn * dx + e.radius * .43, e.radius * .8, e.radius * .54,
                 0xffc656, look.light * .48);
            cairo_destroy(c);
        }
    }
    Sound delivery(const Reaction& face, Sound speech) const {
        if (speech.cut != actor)
            speech = {speech.frame, actor, .92, 0, 0, 0, 0, 0, "-"};
        if (speech.gap < .01 && speech.key != "m" && face.part > 0) {
            speech.width = .52 + .30 * face.smile;
            speech.gap = face.part;
            speech.jaw = face.jaw;
        }
        return speech;
    }

    void perform(C* c, const Posture& post, const Look& look, const Reaction& face, Sound speech,
                 const HeadTilt* head = nullptr) const {
        speech = delivery(face, speech);
        Cel out(neutral.get(), 0, 0, neutral.w, neutral.h);
        articulate(out, post, speech, head);
        for (auto& e : eyes)
            eye(out, e, look);
        Layer skull(c);
        if (head) {
            head->paint(c, out);
            head->place(c);
        } else
            out.paint(c);
        for (auto& e : eyes)
            soft(c, e.x, e.y + e.w * 1.24, e.w * 1.65, e.w * .60, 0xfb7262, face.cheek * .21);
        Layer local(c);
        cairo_translate(c, mx, my);
        cairo_rotate(c, tilt);
        cairo_scale(c, r, r);
        LipStyle style;
        style.lightInk = !actor;
        style.ink = actor ? 1.05 : 1.13;
        style.smile = (yaw > 48 ? .112 : .195) * face.smile;
        style.gloss = actor ? .34 : .63;
        if (yaw > 48) {
            style.profile = 1;
            style.edge = yaw < 54 ? .89 : yaw > 60 ? .975 : 1.;
            style.corner = -.018;
            if (yaw < 60)
                speech.gap *= .84;
        }
        drawLips(c, speech, r, style);
    }
};

inline std::map<string, Portrait> readPortraits(const string& path, const std::map<string, S*>& sheets) {
    std::ifstream input(path);
    std::string row;
    std::map<string, Portrait> cast;
    while (std::getline(input, row)) {
        if (row.empty() || row[0] == '#')
            continue;
        std::istringstream r(row);
        string id, sheet;
        int x, y, w, h, actor, count;
        double mx, my, angle, radius, width, cx, cy, yaw;
        if (!(r >> id >> sheet >> x >> y >> w >> h >> actor >> mx >> my >> angle >> radius >> width >>
              cx >> cy >> yaw >> count) ||
            radius <= 0 || count < 0 || count > 2 || cast.contains(id) || mx < width || mx + width > w ||
            my < 14 || my + 14 > h)
            throw std::runtime_error("Invalid registration: " + row);
        Portrait face{
            actor, mx, my, angle, radius, width, cx, cy, yaw, {}, Cel(sheets.at(sheet), x, y, w, h), {}};
        for (int i = 0; i < count; i++) {
            SocketDrawing e;
            if (!(r >> e.x >> e.y >> e.angle >> e.w >> e.upper >> e.lower >> e.pupilX >> e.pupilY >>
                  e.radius) ||
                e.w <= 0 || e.radius <= 0)
                throw std::runtime_error("Invalid eye: " + id);
            face.eyes.push_back(e);
        }
        std::string middle, closed;
        if (r >> middle) {
            if (!(r >> closed))
                throw std::runtime_error("Incomplete eyelid pair: " + id);
            for (const auto& replacement : {middle, closed})
                face.lids.emplace_back(sheets.at(replacement), x, y, w, h);
        }
        face.registerMouth();
        cast.emplace(id, std::move(face));
    }
    return cast;
}
} // namespace studio
