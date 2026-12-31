#pragma once
// The elbow remains off screen even at full reach. Keep the arm a coherent
// volume as the elbow swings, with the cel shadow and specular rim turning
// with that volume rather than extending the slope of the hand's lighting.
void forearm(C* c, const Pose& z) {
    Pt d = unit(-z.k.v[4] * degree), v = {-d.y, d.x};
    Pt p = z.project({0, 885, height(0, 885, -1)}), q = z.project({803, 940, height(803, 940, 3)});
    Pt low = z.project({407, 1136, 0}), mid = (p + low) * .5, arm = mid - d * 1650;
    Pt a = arm - v * 188, b = arm + v * 191, t = unit(-.594 + z.turn);
    auto top = [&]() {
        move(c, a);
        bez(c, a + d * 702 + v * 22, p - t * 142 - v * 1, p);
    };
    auto underside = [&]() {
        move(c, q);
        bez(c, q - t * 66, low + t * 42, low);
        bez(c, low - d * 193 + v * 4, b + d * 710 + v * 28, b);
    };
    cairo_save(c);
    top();
    bez(c, p + t * 28, p + t * 72 + v * 3, z.project({135, 817, 15}));
    line(c, z.project({803, 781, 45}));
    line(c, z.project({796, 897, 28}));
    line(c, q);
    bez(c, q - t * 66, low + t * 42, low);
    bez(c, low - d * 193 + v * 4, b + d * 710 + v * 28, b);
    cairo_close_path(c);
    Pt g = mid - v * 152, h = mid + v * 164;
    auto shade = cairo_pattern_create_linear(g.x, g.y, h.x, h.y);
    stop(shade, 0, 0xe0a080);
    stop(shade, .13, 0xca8c77);
    stop(shade, .37, 0xc28574);
    stop(shade, .65, 0xb57b71);
    stop(shade, .9, 0xa06c69);
    stop(shade, 1, 0x955f62);
    cairo_set_source(c, shade);
    cairo_fill_preserve(c);
    cairo_pattern_destroy(shade);
    cairo_clip(c);
    move(c, low - d * 33);
    bez(c, low - d * 365 - v * 47, mid - d * 495 + v * 54, b - v * 97);
    line(c, b + v * 130);
    line(c, low + v * 130);
    cairo_close_path(c);
    rgba(c, 0x63374c, .19);
    cairo_fill(c);
    move(c, a);
    line(c, a + v * 88);
    bez(c, a + d * 652 + v * 51, p - d * 248 + v * 50, p);
    line(c, p - v * 80);
    cairo_close_path(c);
    rgba(c, 0xffba81, .12);
    cairo_fill(c);
    top();
    bez(c, p - t * 147 + v * 18, a + d * 682 + v * 39, a + v * 14);
    cairo_close_path(c);
    rgba(c, 0xffc88b, .90);
    cairo_fill(c);
    move(c, mid - d * 214 - v * 13);
    bez(c, mid - d * 98 - v * 53, mid + d * 8 - v * 47, mid + d * 83 - v * 41);
    stroke(c, 0x93544e, 1.19, .32);
    move(c, mid - d * 321 + v * 29);
    bez(c, mid - d * 216 + v * 16, mid - d * 131 + v * 18, mid - d * 91 + v * 24);
    stroke(c, 0x854744, 1.03, .18);
    cairo_restore(c);
    top();
    stroke(c, 0xffdfab, 2.67, .98);
    underside();
    stroke(c, 0x804946, 1.69, .81);
}

// Projected border of Aoi’s near sleeve on the new shoulder cel. The
// contour belongs to Aoi even when Ren moves back towards camera left.
double edgeAt(double y) {
    static const double xs[] = {1380, 1304, 1248, 1213, 1182, 1164, 1151, 1139,
                                1127, 1114, 1100, 1086, 1074, 1060, 1049, 1041};
    double u = clamp((y - 428) / 35., 0., 14.9999);
    int k = int(u);
    return xs[k] + (u - k) * (xs[k + 1] - xs[k]);
}
void overlay(C* c, S* a) {
    cairo_set_source_surface(c, a, 0, 0);
    cairo_paint(c);
}
void drawArm(S* arm, SurfaceHand& hand, const Pose& p) {
    hand.draw(p);
    C* a = cairo_create(arm);
    cairo_set_operator(a, CAIRO_OPERATOR_CLEAR);
    cairo_paint(a);
    cairo_set_operator(a, CAIRO_OPERATOR_OVER);
    forearm(a, p);
    overlay(a, hand.film);
    cairo_destroy(a);
    cairo_surface_flush(arm);
}
