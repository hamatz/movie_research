#pragma once
struct Mouth {
    double x, y, width, open, angle, smile;
    int skin, dark, tongue;
};
// Coordinates are original sheet coordinates. Mouth poses are new vector cels,
// drawn above the untouched painting and held for two frames at a time.
const Mouth lips[12] = {{},
                        {1136.6, 206.3, 19, 7.4, -.17, -.5, 0xd9af9e, 0x673739, 0xad655e},
                        {286.1, 592.4, 13, 4.1, .40, -.22, 0xd7a78d, 0x6c3430, 0xb06b5e},
                        {},
                        {438.5, 922.2, 23.5, 8.4, -.28, .48, 0xdab09c, 0x6b3b3c, 0xb97368},
                        {969.1, 960.2, 43.4, 17.1, .15, -.68, 0xbf8d79, 0x502827, 0x98574a},
                        {},
                        {1104, 169.7, 43.2, 32, -.26, .82, 0xb58f87, 0x45232a, 0x98505a},
                        {343.6, 616.7, 34.9, 11, -.10, -.25, 0xd9a993, 0x623636, 0xb26961},
                        {997.6, 625.4, 68, 16.4, -.06, .98, 0xe1ac93, 0x6b3531, 0xb67165},
                        {},
                        {}};
// Cover the painted mouth with the local cel colour. A soft edge retains
// the variation in illumination across the cheek.
void cover(cairo_t* c, cairo_surface_t* s, int j) {
    int left = 0, top = 0, right = 0, bottom = 0;
    switch (j) {
    case 1:
        left = 1125;
        right = 1148;
        top = 201;
        bottom = 212;
        break;
    case 2:
        left = 281;
        right = 294;
        top = 588;
        bottom = 598;
        break;
    case 4:
        left = 426;
        right = 453;
        top = 916;
        bottom = 928;
        break;
    case 5:
        left = 945;
        right = 993;
        top = 951;
        bottom = 976;
        break;
    case 7:
        left = 1080;
        right = 1128;
        top = 158;
        bottom = 197;
        break;
    case 8:
        left = 325;
        right = 363;
        top = 611;
        bottom = 624;
        break;
    case 9:
        left = 961;
        right = 1035;
        top = 613;
        bottom = 638;
        break;
    default:
        return;
    }
    auto pixels = cairo_image_surface_get_data(s);
    auto read = [&](int x, int y, int channel) {
        return pixels[y * cairo_image_surface_get_stride(s) + 4 * x + channel] / 255.;
    };
    cairo_save(c);
    if (j == 5) {
        cairo_move_to(c, 943, 946);
        cairo_line_to(c, 996, 946);
        cairo_line_to(c, 994, 966);
        cairo_line_to(c, 989, 978);
        cairo_line_to(c, 943, 978);
        cairo_close_path(c);
        cairo_clip(c);
    }
    for (int x = left - 1; x <= right + 1; x++) {
        int from = top, to = bottom;
        if (j == 2) {
            from = 588 + int(.39 * (x - left));
            to = 594 + int(.39 * (x - left));
        }
        if (j == 4) {
            from = 923 - int(.32 * (x - left));
            to = 928 - int(.32 * (x - left));
        }
        if (j == 5) {
            from = 949 + int(.10 * (x - left));
            to = 971 + int(.16 * (x - left));
        }
        if (j == 7) {
            from = 160 - int(.2 * (x - left));
            to = 197 - int(.04 * (x - left));
        }
        if (j == 8)
            from = 609;
        if (j == 9) {
            from = 615 - int(.05 * (x - left));
            to = 638 - int(.08 * (x - left));
        }
        int delta = (j == 5 || j == 7 || j == 9) ? 7 : j == 8 ? 4 : 0;
        int sx = clamp(x, left + 2 + delta, right - 2 - delta);
        cairo_pattern_t* p = cairo_pattern_create_linear(0, from, 0, to);
        for (int k = 0; k < 2; k++) {
            int sy = k ? to + 1 : from - 1;
            auto sample = [&](int channel) {
                std::array<double, 15> p{};
                for (int u = -delta; u <= delta; u++)
                    p[u + delta] = read(sx + u, sy, channel);
                std::sort(p.begin(), p.begin() + 2 * delta + 1);
                return p[delta];
            };
            double alpha = (x < left || x > right) ? .4 : 1;
            cairo_pattern_add_color_stop_rgba(p, k, sample(2), sample(1), sample(0), alpha);
        }
        cairo_set_source(c, p);
        cairo_rectangle(c, x, from, 1, to - from + 1);
        cairo_fill(c);
        cairo_pattern_destroy(p);
    }
    cairo_restore(c);
}
void mouth(cairo_t* c, cairo_surface_t* s, int j, double q) {
    auto m = lips[j];
    if (!m.width)
        return;
    cairo_save(c);
    cairo_set_antialias(c, CAIRO_ANTIALIAS_NONE);
    cover(c, s, j);
    cairo_set_antialias(c, CAIRO_ANTIALIAS_BEST);
    double a = q < .09 ? 0 : (q < .39 ? .32 : (q < .7 ? .64 : 1.));
    double r = m.width * .5 * (a == 0 ? 1 : (.77 + .23 * a)), d = m.open * a;
    // Explicit poses for O, I, U and E. The profile has a stationary lip edge.
    if (q == 2) {
        r = m.width * .302;
        d = m.open * .90;
    }
    if (q == 3) {
        r = m.width * .499;
        d = m.open * .32;
    }
    if (q == 4) {
        r = m.width * .226;
        d = m.open * .51;
    }
    if (q == 5) {
        r = m.width * .482;
        d = m.open * .68;
    }
    cairo_translate(c, m.x + (j == 2 ? r - m.width * .5 : 0), m.y);
    cairo_rotate(c, m.angle);
    double k = m.smile * r * (q == 2 || q == 4 ? .06 : .23);
    double upper = k - d * .4, lower = k + d * .91;
    cairo_move_to(c, -r, 0);
    cairo_curve_to(c, -r * .64, upper, r * .58, upper, r, 0);
    cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
    double lineW = clamp(m.width * .038, .78, 1.55);
    if (d > 0) {
        cairo_curve_to(c, r * .45, lower, -r * .55, lower, -r, 0);
        cairo_close_path(c);
        rgba(c, m.dark);
        cairo_fill_preserve(c);
        cairo_save(c);
        cairo_clip_preserve(c);
        cairo_new_path(c);
        rgba(c, m.tongue);
        cairo_save(c);
        cairo_translate(c, -r * .05, k * .8 + d * .73);
        cairo_scale(c, r * .96, d * .55);
        dot(c, 0, 0, 1);
        cairo_restore(c);
        if (a > .5 && q != 2 && q != 4 && (j == 5 || j == 7 || j == 9)) {
            rgba(c, j == 7 ? 0xd3c1c6 : 0xf4e0d9);
            cairo_move_to(c, -.85 * r, -d * .8);
            cairo_line_to(c, .9 * r, -d * .8);
            cairo_line_to(c, .87 * r, 0);
            cairo_curve_to(c, r * .4, upper + .19 * d, -r * .35, upper + .19 * d, -.84 * r, 0);
            cairo_fill(c);
        }
        cairo_restore(c);
        cairo_move_to(c, -r, 0);
        cairo_curve_to(c, -r * .64, upper, r * .58, upper, r, 0);
        cairo_curve_to(c, r * .45, lower, -r * .55, lower, -r, 0);
        cairo_set_line_width(c, lineW * .7);
        rgba(c, 0x512d2a, .78);
        cairo_stroke(c);
    } else {
        cairo_set_line_width(c, lineW);
        rgba(c, m.dark, .91);
        cairo_stroke(c);
    }
    cairo_restore(c);
}

// The lid and the wet glints are separate cels, positioned in the camera's
// initial framing. No stretching of faces or interpolation between paintings.
void lid(cairo_t* c, double x, double y, double rx, double ry, double rot, int skin, double amt) {
    cairo_save(c);
    cairo_translate(c, x, y);
    cairo_rotate(c, rot);
    cairo_scale(c, rx, ry);
    cairo_move_to(c, -1.04, .22);
    cairo_curve_to(c, -1.02, -1.51, .82, -1.47, 1.04, .07);
    cairo_curve_to(c, .95, 1.28, -.95, 1.28, -1.04, .22);
    cairo_save(c);
    cairo_clip_preserve(c);
    cairo_new_path(c);
    double v = amt * .28, sag = -.79 + amt * 1.18;
    rgba(c, skin);
    cairo_move_to(c, -1.2, -1.2);
    cairo_line_to(c, 1.2, -1.2);
    cairo_line_to(c, 1.2, .14);
    if (amt > .8) {
        cairo_line_to(c, 1.2, 1);
        cairo_line_to(c, -1.2, 1);
    } else {
        cairo_curve_to(c, .67, v + sag + .06, -.57, v + sag + .06, -1.2, v + .14);
    }
    cairo_fill(c);
    rgba(c, 0x8d5645, .42);
    cairo_move_to(c, -.73, -.48);
    cairo_curve_to(c, -.58, -.66, .06, -.81, .67, -.51);
    cairo_curve_to(c, .19, -.7, -.39, -.69, -.73, -.48);
    cairo_fill(c);
    cairo_restore(c);
    cairo_new_path(c);
    cairo_move_to(c, -1.03, v);
    cairo_curve_to(c, -.41, v + sag, .46, v + sag, 1, .09);
    cairo_curve_to(c, .61, v + sag + .20, -.47, v + sag + .18, -1.03, v);
    rgba(c, 0x402c2c, .96);
    cairo_fill(c);
    double start = .78;
    for (int i = 0; i < 2; i++) {
        double xx = start - .12 * i;
        cairo_move_to(c, xx, .19 + sag * (.32 + .125 * i));
        cairo_rel_curve_to(c, .18, 0, .19, .17, .30, .20);
        cairo_rel_line_to(c, -.27, -.08);
        rgba(c, 0x442d32, .92);
        cairo_fill(c);
    }
    cairo_restore(c);
}
void expressions(cairo_t* c, int j, double f, double blink) {
    if (j == 5) {
        double u = sat((f - .145) / .789);
        if (u <= 0)
            return;
        double v = u * (.35 + .65 * u);
        auto trail = [&](double p) {
            double x = 149 + 66 * p - 23 * sin(3.1 * p), y = 97 + 398 * p;
            if (p > .91) {
                double fall = (p - .91) / .09;
                y += 102 * fall * fall;
                x -= fall * 10;
            }
            return std::pair<double, double>(x, y);
        };
        cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
        for (int k = 0; k < 3; k++) {
            double dx = k == 0 ? 0 : k == 1 ? -3.2 : 2.5;
            for (int i = 0; i <= 50; i++) {
                auto [x, y] = trail(std::min(v, .91) * i * .02);
                if (!i)
                    cairo_move_to(c, x + dx, y);
                else
                    cairo_line_to(c, x + dx, y);
            }
            cairo_set_line_width(c, k == 0 ? 8 : k == 1 ? 1.6 : 2.1);
            rgba(c, k == 0 ? 0xffefe0 : k == 1 ? 0x924f39 : 0xfff7e9, k == 0 ? .16 : k == 1 ? .19 : .47);
            cairo_stroke(c);
        }
        auto [x, y] = trail(v);
        double flight = std::max(0., (f - .934) * 8.84);
        y += 470 * flight + 1290 * flight * flight;
        double a = fade(u * 15);
        cairo_save(c);
        cairo_translate(c, x, y);
        cairo_scale(c, 1, 1.23);
        rgba(c, 0xfff9ef, .4 * a);
        dot(c, 0, 0, 8.6);
        rgba(c, 0xfff9ef, .91 * a);
        dot(c, 3, 4, 3.6);
        rgba(c, 0xffffff, .91 * a);
        dot(c, -4, -4, 2.2);
        cairo_restore(c);
        glow(c, x + 3, y + 4, 27, .3 * a);
        return;
    }
    if (blink <= 0)
        return;
    if (j == 1) {
        lid(c, 211, 147, -43, 46, -.33, 0xd3a190, blink);
        lid(c, 419, 100, 64, 41, -.19, 0xce9e8e, blink);
    } else if (j == 4) {
        lid(c, 254, 151, -24, 35, -.20, 0xf4c6a4, blink);
        lid(c, 388, 105, 49, 34, -.18, 0xd5a28f, blink);
    } else if (j == 8) {
        lid(c, 186, 155, -51, 54, -.46, 0xd4a18c, blink);
        lid(c, 449, 83, 105, 54, -.12, 0xcd9a8b, blink);
    }
}
// Two smaller ivory shells share a hinge with the upright scallop. The
// highlight rolls over the fluting as the camera travels toward the clasp.
void petal(cairo_t* c, double light, int side, bool sand) {
    cairo_save(c);
    cairo_translate(c, .025 * side, -.026);
    cairo_rotate(c, side * 1.27);
    cairo_scale(c, .555, .58);
    auto point = [&](double i) {
        double rad = (i / 10. - .5) * 3.44;
        return std::pair<double, double>(.49 * sin(rad), -.48 - .435 * cos(rad));
    };
    auto path = [&]() {
        cairo_new_path(c);
        cairo_move_to(c, -.133, 0);
        auto [x, y] = point(0);
        cairo_curve_to(c, -.19, -.176, -.45, -.204, x, y);
        for (int i = 0; i < 10; i++) {
            auto [x0, y0] = point(i);
            auto [x1, y1] = point(i + 1);
            double tx = x1 - x0, ty = y1 - y0;
            cairo_curve_to(c, x0 + tx * .35 + ty * .19, y0 + ty * .35 - tx * .19,
                           x1 - tx * .35 + ty * .19, y1 - ty * .35 - tx * .19, x1, y1);
        }
        cairo_curve_to(c, .45, -.204, .19, -.176, .133, 0);
        cairo_curve_to(c, .048, .031, -.048, .031, -.133, 0);
        cairo_close_path(c);
    };
    cairo_save(c);
    cairo_translate(c, side * .04, .015);
    path();
    rgba(c, 0x443140, .34);
    cairo_fill_preserve(c);
    for (int i = 0; i < 4; ++i) {
        cairo_set_line_width(c, .056 + .024 * i);
        rgba(c, 0x463143, .088);
        cairo_stroke_preserve(c);
    }
    cairo_new_path(c);
    cairo_restore(c);
    path();
    cairo_set_line_width(c, .053);
    rgba(c, 0x6d4943, .80);
    cairo_stroke_preserve(c);
    cairo_pattern_t* p = cairo_pattern_create_linear(.11 * side, -.10, -.14 * side, -.94);
    cairo_pattern_add_color_stop_rgb(p, 0, .85, .685, .604);
    cairo_pattern_add_color_stop_rgb(p, .44, .91, .764, .714);
    cairo_pattern_add_color_stop_rgb(p, .81, .896, .758, .714);
    cairo_pattern_add_color_stop_rgb(p, 1, sand ? 1 : .95, sand ? .907 : .841, sand ? .771 : .785);
    cairo_set_source(c, p);
    cairo_fill_preserve(c);
    cairo_pattern_destroy(p);
    cairo_clip(c);
    for (int i = 1; i < 10; i++) {
        auto [x, y] = point(i);
        cairo_move_to(c, x * .24, -.108 - .055 * std::abs(x));
        cairo_curve_to(c, .51 * x, y * .40, .73 * x, y * .65, x - .021, y);
        cairo_line_to(c, x + .024, y - .025);
        cairo_curve_to(c, .86 * x + .027, y * .73, .54 * x, y * .38, x * .24,
                       -.108 - .055 * std::abs(x));
        rgba(c, 0x995e58, .32);
        cairo_fill(c);
        auto [u, v] = point(i - .45);
        cairo_move_to(c, u * .28, -.143);
        cairo_line_to(c, u - .038, v - .014);
        cairo_line_to(c, u + .027, v - .014);
        double a = .25 + .17 * light + (sand && side < 0 ? .24 : 0.);
        rgba(c, 0xfff6e3, a);
        cairo_fill(c);
    }
    path();
    cairo_set_line_width(c, .046);
    rgba(c, 0xffefd9, .38);
    cairo_stroke(c);
    for (int i = 2; i < 9; i += 3) {
        auto [x, y] = point(i + .5);
        rgba(c, 0xfff9ef, .35 + .49 * light);
        dot(c, x * .85, y * .86, .019);
    }
    cairo_restore(c);
}
void clasp(cairo_t* c, int j, double f, double t, double za, double aim, double sx, double sy) {
    struct Pin {
        double x, y, w, r;
    };
    const Pin pins[] = {{851, 430, 12, .12},
                        {1010, 231, 66, -.08},
                        {886, 205, 124, .11},
                        {},
                        {1002, 160, 65, 0},
                        {},
                        {},
                        {},
                        {887, 174, 134, -.06},
                        {960, 201, 156, .12},
                        {},
                        {655, 367, 166, -.03}};
    auto pin = pins[j];
    if (!pin.w)
        return;
    double first = W * za / 672;
    cairo_save(c);
    cairo_translate(c, sx + (aim - .5) * 672 * (za - 1) + (pin.x - W * .5) / first,
                    sy - 2 * (za - 1) + (pin.y - H * .5) / first);
    cairo_scale(c, pin.w / first, pin.w / first);
    cairo_rotate(c, pin.r);
    if (j == 11)
        cairo_scale(c, 1, .775);
    double light = (j == 11 ? std::pow(sat(1 - std::abs(f - .52) * 6), 2) : .35 + .32 * sin(t * 2.8));
    petal(c, light, -1, j == 11);
    petal(c, light, 1, j == 11);
    rgba(c, 0x946350, .62);
    dot(c, 0, -.040, .065);
    rgba(c, 0xfce1c6);
    dot(c, -.005, -.049, .049);
    rgba(c, 0xffffee);
    dot(c, -.018, -.065, .024);
    glow(c, -.013, -.056, .21, .37 + .22 * light);
    if (j == 11)
        glow(c, -.435, -.345, .38, .8 * light);
    cairo_restore(c);
}
void motes(cairo_t* c, int j, double f, double t) {
    // Lit flecks with a slowly varying horizontal breeze. The emission is strongest
    // at the hair tips, then carried upwards over the sea.
    const double origin[] = {.655, .88, .78, .94, .775, .975, 0, 0, .735, .75, .652, .70};
    if (j == 6 || j == 7 || j == 11)
        return;
    int n[] = {22, 33, 38, 10, 44, 19, 0, 0, 68, 132, 258, 0};
    double warm = j == 10 ? 1. - fade((f - .1) / .89) : 1.;
    cairo_set_operator(c, CAIRO_OPERATOR_ADD);
    for (int i = 0; i < n[j]; i++) {
        auto s = seeds[i];
        double u = wrap(s.a + t * (.072 + .108 * s.b), 1.);
        double height = j == 0 ? .63 : 1.2;
        double y = H * ((j == 0 ? .59 : 1.06) - height * u);
        double x = W * (origin[j] + (s.c - .5) * (j == 0 ? .16 : .61) + u * .14);
        x += sin(s.e * TAU + t * .75) * 21 + 18 * sin(u * 8 + s.d * TAU) + 22 * (s.b - .5);
        double vis = fade(u * 9) * fade((1 - u) * 5) * (.74 + .25 * sin(s.f * TAU + t * 3.7));
        if (j == 10) {
            double dt = f * 4.1 + s.a * .42;
            x = W * (.62 + .13 * (s.e - .5) + .3 * (s.c - .4) * dt + .045 * dt) + 12 * sin(t + 5 * s.c);
            y = H * (.50 + (s.f - .55) * .9 - dt * (.08 + .25 * s.b) - .022 * dt * dt);
            vis = (.76 + .24 * sin(t * 5 + s.e * TAU)) * warm;
        } else {
            if (i % 6 == 0)
                x -= W * (j == 0 ? .09 : .55);
            if (j == 9)
                vis *= .5 + .55 * fade(f);
            if ((j == 1 || j == 4 || j == 8 || j == 9) && x > W * .28 && x < W * .76 && y > H * .18 &&
                y < H * .78)
                vis *= .18;
        }
        if (x < -60 || x > W + 60 || y < -60 || y > H + 60 || vis < .015)
            continue;
        double r = (.78 + s.b * s.b * 2.9) * (j == 0 ? .58 : 1);
        if (i % 11 == 0) {
            glow(c, x, y, r * 16, .50 * vis);
            continue;
        }
        glow(c, x, y, r * 6, .95 * vis);
        rgba(c, 0xffedc5, vis * .86);
        dot(c, x, y, r);
    }
    cairo_set_operator(c, CAIRO_OPERATOR_OVER);
}
void rain(cairo_t* c, int j, double t) {
    for (size_t i = 0; i < seeds.size(); ++i) {
        auto s = seeds[i];
        double depth = .22 + s.c * .92;
        double y = wrap(H * s.a + t * 1395 * depth, H + 160) - 70;
        double x = wrap((W + 190) * s.b - t * 182 * depth, W + 190) - 60;
        double len = (10 + 30 * s.f) * depth;
        double vis = (j == 6 ? .255 : .17) * (.25 + .75 * s.e);
        if (j == 7 && x > W * .25 && x < W * .86)
            vis *= .08;
        cairo_set_line_width(c, .4 + depth * s.d * 1.35);
        rgba(c, 0xd5e9ff, vis);
        cairo_move_to(c, x, y);
        cairo_line_to(c, x - len * .13, y + len);
        cairo_stroke(c);
    }
}
void glints(cairo_t* c, int j, double t) {
    if (j != 0 && j != 1 && j != 2 && j != 4 && j != 10)
        return;
    for (int i = 0; i < 135; i++) {
        auto s = seeds[i];
        double x = 0, y = 0, b = s.a;
        if (j == 0) {
            x = 660 + (s.b - .5) * (105 + 375 * b);
            y = 356 + 180 * b;
            if (b > .11 && (x > 760 || x < 542))
                continue;
        }
        if (j == 1) {
            x = 298 + 130 * s.b;
            y = 310 + 141 * b;
        }
        if (j == 2) {
            x = 8 + 425 * s.b;
            y = 391 + 318 * b;
        }
        if (j == 4) {
            x = 14 + 515 * s.b;
            y = 415 + 305 * b;
        }
        if (j == 10) {
            x = 757 + 331 * s.b;
            y = 480 + 180 * b;
        }
        double a = std::pow(sat(sin(t * (1.85 + s.f * 2.12) + s.c * TAU)), 7);
        if (a < .03)
            continue;
        x += 4 * sin(t * 1.65 + TAU * s.e);
        y += 1.9 * sin(t * 2.6 + 14 * s.a);
        cairo_save(c);
        cairo_translate(c, x, y);
        cairo_scale(c, 2.4, .69);
        glow(c, 0, 0, 5 + 6 * s.c, .75 * a);
        rgba(c, 0xfff8df, a);
        dot(c, 0, 0, 1.2 + s.c * 1.15);
        cairo_restore(c);
    }
}
