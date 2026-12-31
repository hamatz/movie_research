#pragma once
#include "native/core/drawing.hpp"
// Orthographic, dorsal side of Ren's right hand. A wrist transform plus
// three linked hinges for each exposed finger. Coordinates in the rest cel.
#include <cstdint>
#include <cstring>
using std::max;
using std::min;
constexpr double degree = TAU / 360;
struct Pt {
    double x = 0, y = 0, z = 0;
    Pt operator+(Pt b) const { return {x + b.x, y + b.y, z + b.z}; }
    Pt operator-(Pt b) const { return {x - b.x, y - b.y, z - b.z}; }
    Pt operator*(double a) const { return {x * a, y * a, z * a}; }
    double len() const { return std::sqrt(x * x + y * y + z * z); }
    double dot(Pt b) const { return x * b.x + y * b.y + z * b.z; }
    Pt norm() const { return *this * (1. / max(.001, len())); }
    Pt cross(Pt b) const { return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x}; }
    Pt yaw(double a) const {
        double cs = cos(a), sn = sin(a);
        return {x * cs - y * sn, x * sn + y * cs, z};
    }
    Pt roll(Pt axis, double a) const {
        return *this * cos(a) + axis.cross(*this) * sin(a) + axis * (axis.dot(*this) * (1 - cos(a)));
    }
};
Pt unit(double a) {
    return {cos(a), sin(a), 0};
}
struct Cue {
    double f;
    std::array<double, 10> v;
};
struct Script {
    std::vector<Cue> keys;
    Script(const char* file) {
        std::ifstream sheet(file);
        std::string row;
        while (getline(sheet, row)) {
            if (row.empty() || row[0] == '#')
                continue;
            std::istringstream reader(row);
            Cue k;
            if (!(reader >> k.f) || (!keys.empty() && keys.back().f >= k.f))
                exit(21);
            for (auto& j : k.v)
                if (!(reader >> j) || !std::isfinite(j))
                    exit(22);
            for (int i = 5; i < 10; i++)
                if (k.v[i] < 0 || k.v[i] > 1)
                    exit(23);
            keys.push_back(k);
        }
        if (keys.size() < 2)
            exit(24);
    }
    // Monotone Hermite interpolation. Change a pose without overshooting
    // the next pose or changing screen direction at a camera cut.
    Cue at(int f) const {
        if (f < keys.front().f || f > keys.back().f)
            exit(25);
        int i = 0;
        while (f > keys[i + 1].f)
            i++;
        Cue k = keys[i];
        k.f = f;
        for (int j = 0; j < 10; j++) {
            auto slope = [&](int n) {
                return (keys[n + 1].v[j] - keys[n].v[j]) / (keys[n + 1].f - keys[n].f);
            };
            auto vel = [&](int n) {
                if (n == 0 || n + 1 >= int(keys.size()))
                    return 0.;
                double a = slope(n - 1), b = slope(n);
                return a * b > 0 ? 2 * a * b / (a + b) : 0.;
            };
            double dt = keys[i + 1].f - keys[i].f, u = (f - keys[i].f) / dt;
            k.v[j] += dt * (fade(u) * slope(i) + u * (1. - u) * ((1. - u) * vel(i) - u * vel(i + 1)));
        }
        return k;
    }
};
struct Digit {
    Pt root, pip, dip, tip;
    double r;
};
const Digit anatomy[4] = {{{661, 412}, {891, 190}, {1063, 127}, {1177, 111}, 73},
                          {{788, 536}, {1060, 352}, {1260, 298}, {1361, 286}, 75},
                          {{849, 691}, {1142, 552}, {1305, 500}, {1390, 478}, 68},
                          {{889, 838}, {1128, 754}, {1225, 705}, {1264, 682}, 55}};
constexpr Pt wrist{142, 1080};
struct Link {
    Pt base, axis;
    double c, s, amount, twist;
    Link() = default;
    void setup(Pt a, Pt b, double bend, double side) {
        base = a;
        auto d = (b - a).norm();
        axis = {-d.y, d.x, 0};
        c = cos(bend);
        s = sin(bend);
        amount = bend;
        twist = side;
    }
    Pt move(Pt p, double weight) const {
        if (weight <= 0)
            return p;
        auto v = p - base;
        if (weight < .999)
            return base + v.roll(axis, amount * weight).yaw(twist * weight);
        return base + (v * c + axis.cross(v) * s + axis * (axis.dot(v) * (1 - c))).yaw(twist);
    }
};
struct Pose {
    Cue k;
    Link bone[4][3];
    Pt root;
    double turn, slant, scale;
    int close;
    explicit Pose(Cue cue, bool closeup = false) : k(cue) {
        auto a = k.v;
        close = closeup;
        scale = close ? 1. : 1. / 2.88;
        root = {a[0], a[1]};
        if (close)
            root = (root - Pt{1065, 386}) * 2.88 + Pt{323, 378};
        turn = a[2] * degree;
        slant = a[3] * degree;
        for (int i = 0; i < 4; i++) {
            auto d = anatomy[i];
            double x = a[i + 5];
            // Side view of the knuckles. The distal hinge follows the
            // proximal one. The little finger inclines into the palm.
            double spread[] = {6.1, 3.7, 1.3, -3.7};
            bone[i][0].setup(d.root, d.pip, x * .24, x * spread[i] * degree);
            bone[i][1].setup(d.pip, d.dip, x * .71, x * .56);
            bone[i][2].setup(d.dip, d.tip, x * .46, x * .29);
        }
    }
    Pt project(Pt a) const {
        static Pt lengthwise = Pt{.805, -.593, 0}.norm();
        return root + (a - wrist).roll(lengthwise, slant).yaw(turn) * scale;
    }
    Pt point(Pt a, int i) const {
        if (i >= 0) {
            auto d = anatomy[i];
            double s = (a - d.root).dot((d.pip - d.root).norm());
            double u = (a - d.pip).dot((d.dip - d.pip).norm());
            double v = (a - d.dip).dot((d.tip - d.dip).norm());
            a = bone[i][2].move(a, ramp(v, -.61 * d.r, .77 * d.r));
            a = bone[i][1].move(a, ramp(u, -.68 * d.r, .79 * d.r));
            a = bone[i][0].move(a, ramp(s, 0, d.r * 2.22));
        }
        return project(a);
    }
    Pt tip(int i) const {
        auto d = anatomy[i];
        return point(d.tip + (d.tip - d.dip).norm() * (d.r * .66), i);
    }
};
// A convex dorsal surface in rest position. The thumb stays behind
// the index metacarpal, moving with the hand. All depth tests share
// the same coordinate space, including when the fingers fold under.
int digitAt(double x, double y) {
    if (x < 607)
        return -1;
    if (y < 410 - .635 * (x - 790)) {
        if (x < 790 && y < 349 - .63 * (x - 625))
            return -1;
        return 0;
    }
    if (y < 580 - .52 * (x - 892))
        return 1;
    if (y < 746 - .36 * (x - 925))
        return 2;
    return 3;
}
double height(double x, double y, int i) {
    double v = (x - 142) * .593 + (y - 1080) * .805;
    double back = 101 * sqrt(max(.01, 1 - v * v / 123000.));
    if (i < 0)
        return back;
    Pt p{x, y};
    auto d = anatomy[i];
    double along = (p - d.root).dot((d.pip - d.root).norm());
    double chord = 1e12;
    auto segment = [&](Pt a, Pt b, double r, double r2) {
        Pt axis = b - a;
        double u = sat((p - a).dot(axis) / axis.dot(axis));
        chord = min(chord, (p - a - axis * u).len() / (r + (r2 - r) * u));
    };
    segment(d.root, d.pip, 1.32 * d.r, 1.09 * d.r);
    segment(d.pip, d.dip, 1.09 * d.r, .88 * d.r);
    segment(d.dip, d.tip, .88 * d.r, .75 * d.r);
    double h = d.r * (1.01 - .23 * ramp(along, 100, 520)) * sqrt(max(.008, 1 - chord * chord));
    double blend = ramp(along, 0, d.r * 2.26);
    return h * blend + back * (1 - blend);
}
using Pixel = uint32_t;
int ch(Pixel p, int offset) {
    return (p >> offset) & 255;
}
Pixel argb(double a, double r, double g, double b) {
    auto value = [](double q) { return (Pixel)clamp(q + .5, 0., 255.); };
    return (value(a) << 24) | (value(r) << 16) | (value(g) << 8) | value(b);
}
constexpr int NX = 1672, NY = 941;
constexpr int px = NX * NY;
Pixel* pixels(S* surf) {
    return (Pixel*)cairo_image_surface_get_data(surf);
}
struct Node {
    Pt p, world;
    int which;
};
struct SurfaceHand {
    std::vector<Node> veg;
    std::vector<std::array<int, 3>> tri;
    const Pixel* paint;
    double restArea;
    std::vector<float> depth;
    S* film;
    SurfaceHand(S* ref) : depth(px) {
        if (cairo_image_surface_get_width(ref) != NX || cairo_image_surface_get_height(ref) != NY)
            exit(27);
        paint = pixels(ref);
        film = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, NX, NY);
        // Regular surface patches with a finer grid near knuckles. Store
        // independent UV coordinates, position, and depth on each vertex.
        const int step = 5;
        std::map<int, int> cache;
        auto at = [&](int x, int y) {
            int k = y * NX + x;
            auto iter = cache.find(k);
            if (iter != cache.end())
                return iter->second;
            int i = digitAt(x, y);
            int id = veg.size();
            veg.push_back({{double(x), double(y), height(x, y, i)}, {}, i});
            return cache[k] = id;
        };
        for (int y = 0; y < NY - 1; y += step)
            for (int x = 0; x < NX - 1; x += step) {
                int x1 = min(NX - 1, x + step), y1 = min(NY - 1, y + step);
                if (((paint[y * NX + x] | paint[y * NX + x1] | paint[y1 * NX + x] |
                      paint[y1 * NX + x1]) >>
                     24) < 6)
                    continue;
                int a = at(x, y), b = at(x1, y), c = at(x1, y1), d = at(x, y1);
                tri.push_back({a, b, c});
                tri.push_back({a, c, d});
            }
    }
    ~SurfaceHand() { cairo_surface_destroy(film); }
    Pixel sample(double x, double y, double shade) const {
        x = clamp(x, 0., NX - 1.01);
        y = clamp(y, 0., NY - 1.01);
        int ix = int(x), iy = int(y);
        const Pixel* q = paint + iy * NX + ix;
        double u = x - ix, v = y - iy;
        auto channel = [&](int c) {
            return (1 - v) * ((1 - u) * ch(q[0], c) + u * ch(q[1], c)) +
                   v * ((1 - u) * ch(q[NX], c) + u * ch(q[NX + 1], c));
        };
        double a = channel(24);
        if (a < 10)
            return 0;
        // Across the carpus blend the paler forearm with the dorsal material.
        const double feather = 1. - ramp(y, 815, 908) * ramp(x, 795, 626) *
                                        (1. - ramp(x, 4, 105) * ramp(940 - y, 1, 108)) *
                                        ramp(y + x * .47, 889, 936);
        double k = min(255. / a, 1.031) * feather;
        // Dorsal cast shade as the distal joint rolls away from the light.
        return argb(a * k, k * channel(16) * shade, k * channel(8) * shade,
                    k * channel(0) * (.28 + .72 * shade));
    }
    void raster(const Node& a, const Node& b, const Node& c) {
        Pt o = a.world, u = b.world - o, v = c.world - o;
        Pt du = b.p - a.p, dv = c.p - a.p;
        double det = u.x * v.y - v.x * u.y;
        if (det < .0002)
            return;
        int x0 = max(0, int(ceil(min({o.x, b.world.x, c.world.x}) - .5)));
        int x1 = min(NX - 1, int(floor(max({o.x, b.world.x, c.world.x}) - .5)));
        int y0 = max(0, int(ceil(min({o.y, b.world.y, c.world.y}) - .5)));
        int y1 = min(NY - 1, int(floor(max({o.y, b.world.y, c.world.y}) - .5)));
        if (y0 > y1 || x0 > x1)
            return;
        double fraction = det / restArea;
        double shade = 1. - .18 * ramp(1. - fraction, .31, .86);
        for (int y = y0; y <= y1; y++)
            for (int x = x0; x <= x1; x++) {
                double l = x + .5 - o.x, m = y + .5 - o.y;
                double s = (v.y * l - v.x * m) / det, t = (u.x * m - u.y * l) / det;
                if (s < -.00001 || t < -.00001 || s + t > 1.00001)
                    continue;
                double z = o.z + u.z * s + v.z * t;
                int k = y * NX + x;
                if (z <= depth[k])
                    continue;
                Pt uv = a.p + du * s + dv * t;
                Pixel p = sample(uv.x, uv.y, shade);
                if (p) {
                    depth[k] = z;
                    pixels(film)[k] = p;
                }
            }
    }
    void draw(const Pose& z) {
        cairo_surface_flush(film);
        memset(pixels(film), 0, px * 4);
        std::fill(depth.begin(), depth.end(), -1e5);
        restArea = 25 * z.scale * z.scale;
        for (auto& n : veg)
            n.world = z.point(n.p, n.which);
        for (auto& f : tri)
            raster(veg[f[0]], veg[f[1]], veg[f[2]]);
        cairo_surface_mark_dirty(film);
    }
};
// Below the wrist the near contour carries the sunrise, the inside of
// the forearm catches cooler bounce from the water. Both follow the elbow.
void move(C* c, Pt p) {
    cairo_move_to(c, p.x, p.y);
}
void line(C* c, Pt p) {
    cairo_line_to(c, p.x, p.y);
}
void bez(C* c, Pt a, Pt b, Pt p) {
    cairo_curve_to(c, a.x, a.y, b.x, b.y, p.x, p.y);
}
