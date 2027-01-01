#pragma once
// Dialogue insert in three-quarter view. Distances are in half-mouth widths.
// The outer line has no stroke around the whole cavity. Separate tapered
// brush marks at the corners and a translucent lower edge leave a light rim.
struct Vowel {
    int n;
    double width, gap, jaw, round, teeth, tongue;
    string name;
};
struct Line {
    std::vector<Vowel> keys;
    Line(const char* file) {
        std::ifstream in(file);
        string line;
        while (getline(in, line)) {
            if (line.empty() || line[0] == '#')
                continue;
            std::istringstream row(line);
            Vowel k;
            if (!(row >> k.n >> k.width >> k.gap >> k.jaw >> k.round >> k.teeth >> k.tongue >> k.name) ||
                (!keys.empty() && k.n != keys.back().n + 1) || k.width <= 0 || k.width > 1.25 ||
                k.gap < 0 || k.gap > 1.3 || k.jaw < 0 || k.jaw > .8 || k.round < 0 || k.round > 1)
                exit(23);
            keys.push_back(k);
        }
        if (keys.empty())
            exit(24);
    }
};
void voice(C* c, const Vowel& key, int drawing = -1) {
    arch::Maxilla row(c, key.n, drawing);
    double w = key.width, g = key.gap, j = key.jaw, o = key.round;
    double loud = ramp(g, .15, 1), part = ramp(g, 0, .13);
    double top = -.267 * g - .045 - .022 * j;
    double low = top + g;
    top += .064 * ramp(g, .40, 1.0) - .022 * ramp(key.teeth, .18, .34) * ramp(g, .1, .22);
    double near = top + g * (.727 - .162 * o) + .103 * (1. - .54 * part);
    double far = top + g * (.449 + .047 * o) + .069 * (1. - .55 * part);
    const double u = -1.06 * w, v = .944 * w, center = .11 * w;
    double span = v - u, peak = row.bow(w, g, o);
    cairo_save(c);
    // The jaw pulls back very slightly. The corners narrow before the vowel.
    cairo_translate(c, row.purse(o, g) - .051 * j, -.038);
    cairo_rotate(c, .016 * j);
    auto roof = [&]() {
        cairo_move_to(c, u, near);
        cairo_curve_to(c, u + span * (.038 - .022 * o), near - .74 * (near - top),
                       peak - .42 * (peak - u), top - .027 * g, peak, top);
        cairo_curve_to(c, peak + .452 * (v - peak), top + .017 * g, v + .012 * w, top + .093 * g, v,
                       far);
    };
    auto lower = [&]() {
        double p = .54 + .011 * o;
        cairo_curve_to(c, v - .01 * w * (1. - o), far + p * (low - far), center + .57 * w,
                       low + .011 * g, center, low);
        cairo_curve_to(c, center - .51 * w, low - .02 * g, u + w * (.025 - .016 * o),
                       near + p * (low - near), u, near);
    };
    // Soft half-tones next to the inner edge, in the same sunset as the face.
    volume(c, -.013, top - .004, w * 1.035, .094 + .023 * o, 0x9e5954, .29);
    volume(c, center, low + .031, w * .97, .14 + .019 * j, 0xe58d82, .31);
    if (g > .004) {
        roof();
        lower();
        cairo_close_path(c);
        cairo_save(c);
        cairo_clip(c);
        auto inside = cairo_pattern_create_linear(0, top, 0, low);
        stop(inside, 0, 0x3d202c);
        stop(inside, .38, 0x5c2c39);
        stop(inside, 1, 0x934653);
        cairo_set_source(c, inside);
        cairo_paint(c);
        cairo_pattern_destroy(inside);
        double h = g * (.14 + .387 * key.tongue);
        double y = low - h, r = w * (.73 - .149 * o);
        ellipse(c, -.112 * w, y + .36 * g, r, .362 * g, 0xb55a66, .9, .046);
        volume(c, -.08 * w, y + .175 * g, r * .94, g * .17, 0xe58987, .58);
        row.enamel(c, g, key.teeth);
        cairo_restore(c);
        cairo_move_to(c, v, far);
        lower();
        auto rim = cairo_pattern_create_linear(u, 0, v, 0);
        stop(rim, 0, 0x582a33, .72);
        stop(rim, .39, 0x743532, .42);
        stop(rim, .73, 0x7d3637, .29);
        stop(rim, 1, 0x512733, .77);
        cairo_set_source(c, rim);
        cairo_set_line_width(c, .018);
        cairo_stroke(c);
        cairo_pattern_destroy(rim);
    }
    roof();
    stroke(c, 0x552935, .029 - .007 * part, .85);
    // Thin, tapered occlusion at the near corner. No dark button at either end.
    cairo_move_to(c, u - .012, near + .004);
    cairo_curve_to(c, u + .021, near - .04, u + .084, near - .067, u + .214, near - .08);
    cairo_curve_to(c, u + .093, near - .045, u + .07, near - .001, u - .012, near + .004);
    rgba(c, 0x4c2930, .68 * (1. - o));
    cairo_fill(c);
    volume(c, v, far, .089, .052, 0x6b3135, .31);
    double y = low + .086 + .025 * j;
    volume(c, .25 * w, y, .40 * w, .08, 0xffb591, .17 + .088 * loud);
    ellipse(c, .32 * w, y, w * .118, .014, 0xffe4c1, .42 + .25 * loud, .028);
    ellipse(c, .492 * w, y - .005, w * .023, .011, 0xfff2d5, .48);
    // The depression beneath the lip settles after the leading edge.
    volume(c, .024 * w, low + .22 + .123 * j, .434 * w, .092, 0x854439, .31);
    ellipse(c, .067 * w, low + .219 + .115 * j, w * .236, .031, 0x8d4b43, .144);
    volume(c, .039 * w, low + .32 + .128 * j, w * .57, .177, 0xfbb092, .16);
    cairo_restore(c);
}
