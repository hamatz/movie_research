#pragma once
#include "native/actors/portrait.hpp"
#include "native/actors/tears.hpp"

namespace coast {
using namespace studio;

struct TrackOnSkin {
    string pose;
    tears::Cue timing;
    tears::Path path;
};

inline std::vector<TrackOnSkin> readTears(const string& path) {
    std::ifstream input(path);
    std::vector<TrackOnSkin> marks;
    string line;
    while (std::getline(input, line)) {
        if (line.empty() || line[0] == '#')
            continue;
        std::istringstream row(line);
        TrackOnSkin mark;
        auto& q = mark.timing;
        if (!(row >> mark.pose >> q.pool >> q.spill >> q.chin >> q.release >> q.radius))
            throw std::runtime_error("Invalid tear: " + line);
        q.validate();
        for (auto& p : mark.path.mark)
            if (!(row >> p.x >> p.y))
                throw std::runtime_error("Missing cheek registration: " + line);
        marks.push_back(mark);
    }
    if (marks.empty())
        throw std::runtime_error("Empty tear track");
    return marks;
}

// Loose threads drawn over the held cels. A gust reaches the tips after
// the roots. Each has its own length, phase, weight and taper.
inline void wisp(C* c, double t, tears::Point root, tears::Point mid, tears::Point end, double weight,
                 double phase, int ink) {
    Layer l(c);
    cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
    auto sample = [&](double u) {
        double gust = t - .49 * u;
        double lift = weight * u * u * (sin(gust * 2.65 + phase) + .37 * sin(5.17 * gust + .4 * phase));
        double v = 1 - u;
        return tears::Point{v * v * root.x + 2 * u * v * mid.x + u * u * end.x + .17 * lift,
                            v * v * root.y + 2 * u * v * mid.y + u * u * end.y + lift};
    };
    auto a = sample(0);
    for (int i = 1; i <= 32; i++) {
        double u = i / 32.;
        auto b = sample(u);
        cairo_move_to(c, a.x, a.y);
        cairo_line_to(c, b.x, b.y);
        stroke(c, ink, .39 + 1.64 * (1 - u), .71 * ramp(u, 1.01, .68) * ramp(u, -.02, .09));
        a = b;
    }
}

// Integrate a chain of fixed-length strokes in the projected wind plane.
// Travel through the strand delays the tip and preserves its length.
// The root and its tangent stay attached to the painted lock.
inline void lock(C* c, double t, tears::Point root, double length, double width, double tangent,
                 double bend, double curl, double phase) {
    using tears::Point;
    constexpr int count = 52;
    std::array<Point, count + 1> pts, normals;
    pts[0] = root;
    for (int i = 0; i <= count; i++) {
        double u = i / double(count);
        double age = t - .62 * u;
        double gust = sin(2.8 * age + phase) + .31 * sin(6.4 * age + phase * .79);
        double theta =
            tangent + bend * ramp(u, .04, .62) + curl * ramp(u, .53, 1) + .31 * gust * ramp(u, .06, .83);
        double x = cos(theta), y = sin(theta);
        normals[i] = {-y, x};
        if (i < count)
            pts[i + 1] = {pts[i].x + x * length / count, pts[i].y + y * length / count};
    }
    auto ribbon = [&](double a, double b, int ink, double opacity) {
        auto edge = [&](int i, double side) {
            double u = i / double(count);
            double w =
                width * side * std::pow(std::max(0., sin(std::numbers::pi * std::pow(u, .68))), .91);
            cairo_line_to(c, pts[i].x + normals[i].x * w, pts[i].y + normals[i].y * w);
        };
        cairo_new_path(c);
        for (int i = 0; i <= count; i++)
            edge(i, a);
        for (int i = count; i >= 0; i--)
            edge(i, b);
        cairo_close_path(c);
        rgba(c, ink, opacity);
        cairo_fill(c);
    };
    ribbon(-.56, .53, 0x19182c, .93);
    ribbon(-.46, .20, 0x37364c, .78);
    ribbon(-.50, -.31, 0xfab570, .44 + .14 * cos(t * 2.8 + phase));
    ribbon(.26, .40, 0x746a81, .41);
}

inline void breeze(C* c, double t, const string& name) {
    if (name == "sight" || name == "answer") {
        bool side = name == "sight";
        if (side) {
            lock(c, t, {676, 288}, 652, 14, .74, -.59, .13, .55);
            lock(c, t, {675, 310}, 634, 6, .76, -.59, .13, .72);
            wisp(c, t, {546, 248}, {893, 342}, {1183, 302}, 46, 1.4, 0x232335);
            wisp(c, t, {582, 339}, {782, 538}, {1254, 465}, 59, .74, 0x302937);
            wisp(c, t, {678, 195}, {1010, 247}, {1247, 381}, 38, 3.1, 0x73628a);
            wisp(c, t, {383, 111}, {408, 293}, {515, 344}, 7, 1., 0x66333d);
            wisp(c, t, {144, 330}, {98, 638}, {28, 685}, 20, 1., 0xffbd7b);
        } else {
            lock(c, t, {813, 371}, 566, 13, .7, -.74, -.41, .81);
            lock(c, t, {812, 379}, 563, 6, .74, -.75, -.42, 1.12);
            wisp(c, t, {691, 221}, {1007, 279}, {1243, 427}, 43, 1.4, 0x242438);
            wisp(c, t, {814, 395}, {1041, 553}, {1258, 419}, 68, .6, 0x292535);
            wisp(c, t, {828, 413}, {1095, 597}, {1243, 470}, 57, .9, 0x746685);
            wisp(c, t, {233, 235}, {95, 417}, {47, 703}, 27, 1., 0xffbc82);
        }
    } else if (name == "duo" || name == "gust") {
        bool low = name == "duo";
        double y = low ? 386 : 179;
        lock(c, t, {1048, 298}, 515, 9, .86, low ? -1.21 : -1.6, low ? .78 : .56, .24);
        lock(c, t, {1092, 396}, 464, 12, .73, low ? -.82 : -1.31, low ? 1.30 : .72, .82);
        lock(c, t, {1101, 414}, 468, 3.6, .73, low ? -.85 : -1.41, low ? 1.42 : .92, 1.17);
        wisp(c, t, {1020, 274}, {1240, 433}, {1551, y}, 43, .5, 0x1a1d31);
        wisp(c, t, {1021, 277}, {1281, 427}, {1559, y + 11}, 41, .8, 0xc18569);
        wisp(c, t, {1074, 374}, {1280, 470}, {1502, y + 122}, 65, .94, 0x141b2d);
    }
}

inline void reflections(C* c, double t, const Portrait& face, const Look& look, double wet) {
    if (look.lid > .18)
        return;
    for (auto& e : face.eyes) {
        double r = e.radius;
        Layer l(c);
        cairo_translate(c, e.pupilX + look.x, e.pupilY + look.y);
        cairo_scale(c, r, r);
        double blue = ramp(t, 2.06, 3.55);
        double flash = .51 + .41 * cos(4.9 * t);
        // A sliver of sea reflected below the pupil. Leave the pupil and
        // original amber rim legible even in the very tight cut.
        cairo_arc(c, 0, 0, .89, 0, TAU);
        cairo_clip(c);
        if (!face.actor) {
            soft(c, 0, .51, .98, .31, 0x53e8ff, (.12 + .27 * blue) * (.56 + .44 * look.light));
            for (int i = 0; i < 8; i++) {
                double s = i / 8.;
                double x = -.67 + 1.4 * wrap(.37 * i + .038 * t, 1.);
                double y = .43 + .24 * wrap(.63 * i, .94);
                double light = .5 + .5 * sin(4.1 * t + 19 * s);
                ellipse(c, x, y, .093 * light + .023, .016, 0xfffeeb, light * (.43 + .41 * blue));
            }
            ellipse(c, -.59, -.29, .069, .042, 0xd8fcff, .3 + .45 * flash);
        }
        soft(c, face.actor ? .4 : -.48, -.49, .48, .39, 0xfff5e4, .31 * flash + .08 * wet);
    }
}

inline void lashes(C* c, int frame, const string& name, double lid) {
    double wet = ramp(frame, 262, 319);
    if (!wet)
        return;
    auto rim = [&](double x, double y, double w, double h, double a) {
        Layer local(c);
        cairo_translate(c, x, y);
        cairo_rotate(c, a);
        // Meniscus held by the lower lid.
        cairo_move_to(c, -w, 0);
        cairo_curve_to(c, -w * .44, 2, w * .49, 2, w, -1);
        cairo_curve_to(c, w * .69, h * .78, -w * .61, h * 1.11, -w, 0);
        rgba(c, 0xccefff, .46 * wet);
        cairo_fill_preserve(c);
        stroke(c, 0xfff7e9, 1.25, wet * .86);
        for (int i = 0; i < 5; i++) {
            double v = .5 + .49 * sin(frame * .18 + 4 * i);
            ellipse(c, w * (-.78 + i * .398), i % 2 ? 1.8 : 2.9, 1.2 + 2.6 * v, .79 + v, 0xffffff,
                    wet * .97);
        }
    };
    if (name == "sight") {
        rim(449, 427, 48, 7.3, -.16);
        rim(298, 470, 13, 5, -.56);
        tears::bead(c, {294, 477 + 2.8 * sin(.17 * frame)}, 4.2, 1.16, 0, wet, .52);
    } else {
        if (lid < .76) {
            rim(366, 546, 47, 7, -.153);
            rim(640, 501, 47, 6, -.091);
        } else {
            rim(334, 535, 27, 4, -.47);
            rim(677, 480, 27, 4, .21);
        }
    }
}

// The neck, lip and moisture tracks use the same registered drawing.
// No translation of the torso is allowed in the close-ups.
struct Acting {
    EyeAction expression;
    Neck neck;
    Track<1> tilt;
    Acting(const string& name, const string& pose)
        : expression("acting/" + name + ".eyes"), neck("acting/neck/" + pose + ".tsv"),
          tilt("acting/" + name + ".tilt") {}
    void play(C* c, const Portrait& face, const string& pose, int first, int frame,
              const std::vector<TrackOnSkin>& water) const {
        int f = frame - first;
        auto eyes = expression.at(f);
        auto reaction = expression.reaction(f);
        double t = frame / double(rate);
        HeadTilt head(neck, tilt.sample(f)[0]);
        face.perform(c, Posture{}, eyes, reaction, lines.at(frame), &head);
        {
            Layer l(c);
            head.place(c);
            breeze(c, t, pose);
            reflections(c, t, face, eyes, ramp(frame, 262, 319));
            if (face.actor == 0)
                lashes(c, frame, pose, eyes.lid);
        }
        auto attach = [&](int n) { HeadTilt(neck, tilt.sample(n - first)[0]).place(c); };
        auto jaw = [&](int n) {
            auto line = face.delivery(expression.reaction(n - first), lines.at(n));
            double open = face.r * line.jaw;
            return tears::Point{-sin(face.yaw * TAU / 360.) * open * .89, open};
        };
        for (auto& trail : water)
            if (trail.pose == pose) {
                auto path = trail.path;
                if (pose == "answer") {
                    // A smiling eye closes upwards at the inner corner.
                    // Reattach the meniscus without moving the lower cheek.
                    auto& p = path.mark.front();
                    double closure = ramp(eyes.lid, .52, .98);
                    bool near = p.x > face.mx;
                    p.x += closure * (near ? 12 : -10);
                    p.y += closure * (near ? -23 : -14);
                    path.mark[1].y -= closure * 9;
                }
                tears::draw(c, path, trail.timing, frame, jaw, attach, 3260., 22.);
            }
    }
};
} // namespace coast
