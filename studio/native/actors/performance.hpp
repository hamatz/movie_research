#pragma once
#include "native/core/drawing.hpp"
// Values are authored for the performance, not derived from loudness.
// Each row is a key exposure. Ease between keys without overshooting zero.
using std::max;
using std::min;
using std::string;
struct Mark {
    double x, y, ang, w;
    int rgb;
    double tearX, tearY;
};
struct Beat {
    int f;
    std::array<double, 9> v;
    string note;
};
struct Performance {
    struct Clip {
        int a, b;
        string tag;
        std::vector<Beat> keys;
    };
    std::vector<Clip> shots;
    const Clip* at(int f) const {
        for (auto& p : shots)
            if (p.a <= f && p.b > f)
                return &p;
        return nullptr;
    }
    void read(const char* file, const char* phrases) {
        std::ifstream list(phrases), cue(file);
        string row;
        while (getline(list, row)) {
            if (row.empty() || row[0] == '#')
                continue;
            std::istringstream r(row);
            Clip p;
            if (!(r >> p.a >> p.b >> p.tag) || p.a >= p.b || (!shots.empty() && p.a < shots.back().b))
                exit(12);
            shots.push_back(p);
        }
        if (shots.empty())
            exit(13);
        while (getline(cue, row)) {
            if (row.empty() || row[0] == '#')
                continue;
            std::istringstream r(row);
            Beat k;
            if (!(r >> k.f) || !at(k.f))
                exit(14);
            for (auto& q : k.v)
                if (!(r >> q) || !std::isfinite(q))
                    exit(15);
            r >> k.note;
            if (k.v[0] <= 0 || k.v[0] > 1.5 || k.v[1] < 0 || k.v[1] > 1.55 || k.v[2] < 0 ||
                k.v[2] > .95 || k.note.empty())
                exit(16);
            for (int j : {3, 5, 6, 7})
                if (k.v[j] < 0 || k.v[j] > 1)
                    exit(17);
            for (auto& s : shots)
                if (s.a <= k.f && k.f < s.b) {
                    if (!s.keys.empty() && s.keys.back().f >= k.f)
                        exit(18);
                    s.keys.push_back(k);
                }
        }
        for (auto& s : shots)
            if (s.keys.size() < 2 || s.keys.front().f != s.a || s.keys.back().f != s.b - 1)
                exit(19);
    }
    Beat pose(int f) const {
        if (!at(f))
            exit(20);
        auto& p = at(f)->keys;
        int i = 0;
        while (p[i + 1].f < f)
            ++i;
        if (f == p[i + 1].f)
            return p[i + 1];
        Beat k = p[i];
        k.f = f;
        for (int j = 0; j < 9; j++) {
            auto slope = [&](int i) { return (p[i + 1].v[j] - p[i].v[j]) / (p[i + 1].f - p[i].f); };
            auto tangent = [&](int i) {
                if (i <= 0 || i >= int(p.size()) - 1)
                    return 0.;
                double a = slope(i - 1), b = slope(i);
                return a * b > 0 ? 2 * a * b / (a + b) : 0.;
            };
            double dt = p[i + 1].f - p[i].f, x = (f - p[i].f) / dt;
            k.v[j] +=
                dt * (slope(i) * fade(x) + x * (1. - x) * ((1. - x) * tangent(i) - x * tangent(i + 1)));
        }
        return k;
    }
};
