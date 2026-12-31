#pragma once
// Motion and hand-drawn dialogue cels for a two-sheet 24 fps animatic.
#include <cairo.h>
#include <sstream>
#include <map>
#include <cstdint>
#include "native/camera/lens.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <random>
#include <vector>
using std::clamp;
constexpr int W = 1280, H = 720, rate = 24;
constexpr double TAU = 6.28318530718;
double sat(double x) {
    return clamp(x, 0., 1.);
}
double fade(double x) {
    x = sat(x);
    return x * x * (3 - 2 * x);
}
double wrap(double x, double m) {
    return x - m * std::floor(x / m);
}
void rgba(cairo_t* c, int rgb, double a = 1) {
    cairo_set_source_rgba(c, ((rgb >> 16) & 255) / 255., ((rgb >> 8) & 255) / 255., (rgb & 255) / 255.,
                          sat(a));
}
void dot(cairo_t* c, double x, double y, double r) {
    cairo_arc(c, x, y, r, 0, TAU);
    cairo_fill(c);
}
void glow(cairo_t* c, double x, double y, double r, double a) {
    cairo_pattern_t* p = cairo_pattern_create_radial(x, y, 0, x, y, r);
    cairo_pattern_add_color_stop_rgba(p, 0, 1, .99, .86, a);
    cairo_pattern_add_color_stop_rgba(p, .16, 1, .85, .50, .52 * a);
    cairo_pattern_add_color_stop_rgba(p, .45, 1, .70, .31, .15 * a);
    cairo_pattern_add_color_stop_rgba(p, 1, 1, .73, .35, 0);
    cairo_set_source(c, p);
    cairo_rectangle(c, x - r, y - r, 2 * r, 2 * r);
    cairo_fill(c);
    cairo_pattern_destroy(p);
}
struct Seed {
    double a, b, c, d, e, f;
};
std::vector<Seed> seeds;
#include <string>
#include <iostream>
using C = cairo_t;
using S = cairo_surface_t;
constexpr double F = 1672., V = 940.5;
struct Art {
    S* s;
    int cols, rows;
    double w, h;
    Art(const char* file, int co = 1, int ro = 1) : cols(co), rows(ro) {
        s = cairo_image_surface_create_from_png(file);
        if (cairo_surface_status(s)) {
            std::cerr << "Missing " << file << "\n";
            exit(1);
        }
        w = (double)cairo_image_surface_get_width(s) / cols;
        h = (double)cairo_image_surface_get_height(s) / rows;
    }
    Art(const Art&) = delete;
    Art& operator=(const Art&) = delete;
    ~Art() { cairo_surface_destroy(s); }
    void draw(C* c, int i = 0, double dx = 0, double dy = 0) {
        cairo_save(c);
        cairo_translate(c, dx, dy);
        cairo_scale(c, F / w, V / h);
        cairo_set_source_surface(c, s, -(i % cols) * w, -(i / cols) * h);
        cairo_pattern_set_filter(cairo_get_source(c), CAIRO_FILTER_BILINEAR);
        cairo_paint(c);
        cairo_restore(c);
    }
};
void stop(cairo_pattern_t* p, double q, int col, double a = 1.) {
    cairo_pattern_add_color_stop_rgba(p, q, (col >> 16) / 255., (col >> 8 & 255) / 255.,
                                      (col & 255) / 255., a);
}
void stroke(C* c, int col, double w, double opacity = 1.) {
    rgba(c, col, opacity);
    cairo_set_line_width(c, w);
    cairo_stroke(c);
}
void ellipse(C* c, double x, double y, double rx, double ry, int col, double alpha = 1.,
             double rot = 0.) {
    cairo_save(c);
    cairo_translate(c, x, y);
    cairo_rotate(c, rot);
    cairo_scale(c, rx, ry);
    rgba(c, col, alpha);
    dot(c, 0, 0, 1);
    cairo_restore(c);
}
double ramp(double v, double lo, double hi) {
    return fade((v - lo) / (hi - lo));
}
using Surface = S;
using std::string;
inline void camera(C* c, double zoom, double x, double y) {
    studio::Lens{zoom, x, y}.apply(c);
}
