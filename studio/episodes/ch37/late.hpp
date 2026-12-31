#pragma once
int frameNow;
void memoryFace(C* c, Surface* s, int j) {
    auto q = lines[frameNow];
    if (!q.cut)
        std::exit(23);
    auto m = lips[j];
    cairo_save(c);
    cairo_set_antialias(c, CAIRO_ANTIALIAS_NONE);
    cover(c, s, j);
    cairo_set_antialias(c, CAIRO_ANTIALIAS_BEST);
    double u = m.width * .5;
    cairo_translate(c, m.x, m.y);
    cairo_rotate(c, m.angle);
    cairo_scale(c, u, u);
    drawn(c, q, u * 1.91);
    cairo_restore(c);
}
void farewell(C* c, int j) {
    auto q = lines[frameNow];
    if (!q.cut)
        std::exit(24);
    cairo_save(c);
    if (j == 39) {
        cairo_move_to(c, 980, 605);
        cairo_line_to(c, 1078, 605);
        cairo_line_to(c, 1057, 637);
        cairo_line_to(c, 1044, 646);
        cairo_line_to(c, 1036, 661);
        cairo_line_to(c, 980, 661);
        cairo_clip(c);
        cairo_translate(c, 1037, 632.6);
        cairo_rotate(c, .334);
        pad(c, 0xc28b78, 30.5, 13.45);
        cairo_scale(c, 20.9, 20.9);
        drawn(c, q, 42);
    } else if (j == 15) {
        cairo_translate(c, 1105.1, 536.4);
        cairo_rotate(c, -.286);
        pad(c, 0xc2968e, 28.2, 24.47);
        cairo_scale(c, 19.3, 19.3);
        drawn(c, q, 38);
    } else if (j == 22) {
        cairo_translate(c, 367.4, 906.3);
        cairo_rotate(c, .26);
        pad(c, 0xc79581, 27.74, 5.18);
        cairo_scale(c, 19., 19.);
        drawn(c, q, 38);
    } else
        std::exit(25);
    cairo_restore(c);
}
