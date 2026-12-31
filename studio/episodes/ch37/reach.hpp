#pragma once
void air(C* c, int n, bool near, double amount) {
    const double t = (n - 2122) / 24.;
    cairo_save(c);
    cairo_set_operator(c, CAIRO_OPERATOR_ADD);
    for (int i = 0; i < (near ? 49 : 74); i++) {
        auto q = seeds[i + 50];
        double u = wrap(q.b + t * (.16 + .081 * q.a), 1.);
        auto x =
            (near ? 212 : 914) + (near ? 1420 : 747) * q.c + u * 132 + 18 * sin(q.e * 17 + u * 6.28);
        auto y = 1022 - u * 1150 + 42 * q.a;
        double a = (.33 + .41 * q.e) * ramp(u, .03, .27) * ramp(u, .99, .55) * amount;
        if (near && x > 492 && x < 903 && y < 300)
            a *= .14;
        if (!near && x < 1330 && y > 150 && y < 570)
            a *= .25;
        auto r = .77 + 2.27 * q.a * q.a;
        glow(c, x, y, r * 10, .78 * a);
        ellipse(c, x, y, r, .92 * r, 0xffe4a7, a);
    }
    cairo_restore(c);
}
void tear(C* c, double n) {
    // The same tear visible in the preceding reverse, down to the jaw.
    double go = ramp(n, 2123, 2161), slip = max(0., (n - 2162.) / 9.);
    double sx = 539, sy = 312, dx = 492 - 18 * go, dy = 440 + 135 * go;
    double bx = dx + 3.5 * slip, by = dy + 610 * slip * slip;
    double flash = pow(.5 + .5 * cos(n * .41), 2);
    cairo_move_to(c, sx, sy);
    cairo_curve_to(c, sx - 17, 372, dx + 10, dy - 76, dx, dy);
    stroke(c, 0x854340, 3.3, .27);
    cairo_move_to(c, sx - .8, sy);
    cairo_curve_to(c, sx - 18, 372, dx + 8.7, dy - 76, dx - .8, dy);
    stroke(c, 0xffe5cd, 1.74, .63 - .21 * ramp(n, 2164, 2173));
    if (slip < .22) {
        cairo_move_to(c, dx - 1.1, dy - 13);
        cairo_curve_to(c, dx, dy - 5, dx - 7, dy, dx - 5, by + 4);
        cairo_curve_to(c, dx - 1, by + 8, dx + 4, by + 5, dx + 4, by);
        cairo_close_path(c);
        rgba(c, 0xfadae0, .45);
        cairo_fill(c);
    }
    ellipse(c, bx + .8, by + .8, 5.3, 8.6, 0x804553, .55);
    ellipse(c, bx, by, 4.8, 7.5, 0xffe5d9, .67);
    ellipse(c, bx + .2, by - 1.1, 3.5, 5.3, 0xa66669, .61);
    ellipse(c, bx - 1, by + 3, 2.4, 2.8, 0xfff6e9, .94);
    glow(c, bx, by, 18, .41 * flash);
    shine(c, bx - 2, by + 2, .32 * flash, .82);
    shine(c, 538 + 31 * go, 306 + 9 * go, .48 * flash, 1.43);
}
void profile(C* c, Art& art, const Pose& p) {
    double n = p.k.f, t = (n - 2172) / 24.;
    art.draw(c);
    // The lashes and the contour of the cheek don't give under pressure.
    glow(c, 218, 537, 250, .18 + .06 * sin(4 * t));
    wisp(c, 398, -33, 225, 153, 61, 416, 212, 511, 30 * sin(t * 3 + .7), 2.4, .91);
    wisp(c, 418, -45, 383, 118, 149, 471, 381, 678, 24 * sin(2.9 * t - .3), 1.7, .82);
    wisp(c, 924, -58, 1007, 168, 1191, 339, 1398, 257, 16 * sin(3.7 * t - 1.4), 2.3, .53, 0xffe7dc,
         0x805e77);
    sparkle(c, t, 0, 621, 328, 281, .34);
    shine(c, 674, 141, .54 - .22 * ramp(n, 2172, 2204), 1.18);
    air(c, n, true, .81);
}
void light(C* c, const Pose& p, SurfaceHand& hand) {
    const double n = p.k.f, t = (n - 2172) / 24., pass = p.k.v[9];
    if (!p.close) {
        cairo_save(c);
        cairo_set_source_surface(c, hand.film, 0, 0);
        cairo_paint(c);
        // Match the golden line on the arm to the illuminated wrist.
        Pt j = p.project({0, 885, height(0, 885, -1)}), d = unit(p.turn - .61);
        glow(c, j.x, j.y, 20, .29);
        move(c, j - d * 12);
        bez(c, j - d * 5, j + d * 4, j + d * 11);
        stroke(c, 0xffdfab, 1.72, .63);
        // Soft diffracted edge where the sun is occulted between fingers.
        Pt a = p.tip(0);
        double v = ramp(n, 2146, 2158) * ramp(n, 2164, 2158);
        if (v > 0) {
            glow(c, 834, 562, 193, .48 * v);
            shine(c, 834, 563, .51 * v, 2.1);
            glow(c, a.x - 1, a.y, 71, .21 * v);
        }
        cairo_restore(c);
        return;
    }
    // Aoi stays motionless. Her cheek is not an opaque collision surface.
    // Use a curved boundary so the little finger enters later than the index.
    // Redisplay the exact plate behind the hand: no substitute face or shadow.
    double enter = ramp(n, 2176, 2185), release = ramp(n, 2195, 2208);
    auto raw = pixels(hand.film);
    auto plane = [&](double x, double y) {
        return x - 626 + .19 * (629 - y) - .00064 * (y - 588) * (y - 588) + 198 * pass;
    };
    if (enter > 0) {
        std::vector<Pixel> base(raw, raw + px);
        for (int y = 0; y < NY; y++)
            for (int x = 0; x < NX; x++) {
                int idx = y * NX + x;
                Pixel q = raw[idx];
                if (!(q >> 24))
                    continue;
                double d = plane(x, y);
                double a = (q >> 24) / 255.;
                double sub = ramp(d, -41, 447);
                double edge = 1.;
                for (int off : {-3, 3, -3 * NX, 3 * NX}) {
                    if (idx + off >= 0 && idx + off < px)
                        edge = min(edge, double(base[idx + off] >> 24) / 255.);
                }
                // Keep a narrow gold contour even as the cheek begins to show.
                double light = enter * (.21 + .79 * pass);
                double line = light * ramp(d, -108, 153) * (1. - ramp(edge, 0, .44));
                double under = light * ramp(d, -111, 163);
                double band = exp(-pow((d - 53 - 169 * release) / 111., 2.)) * pass;
                double alpha = 1. - (.085 * enter + .507 * pass) * sub;
                double lift = under * .152 + band * .146;
                double k = alpha + .145 * line;
                auto tint = [&](int i, double b) {
                    double s = ch(q, i), blend = s + (a * b - s) * lift;
                    return min(a * 255., blend * alpha + line * a * b * .34);
                };
                raw[idx] = argb(255 * a * min(1., k), tint(16, 255), tint(8, 219), tint(0, 160));
            }
        cairo_surface_mark_dirty(hand.film);
    }
    cairo_save(c);
    cairo_set_source_surface(c, hand.film, 0, 0);
    cairo_paint(c);
    if (enter > 0) {
        // A strand and highlights cross the submerged fingers without
        // being pushed aside. The line is laid over the exposed sheet only.
        cairo_push_group(c);
        wisp(c, 858, -16, 954, 158, 945, 335, 971, 497, 4 * sin(t * 3), 2.15, .98, 0xfff0dc, 0x845568);
        wisp(c, 971, 497, 1006, 644, 1130, 731, 1258, 752, 4 * sin(t * 3), 2.15, .98, 0xfff0dc,
             0x845568);
        wisp(c, 1106, 217, 1110, 550, 963, 757, 1170, 922, 6 * sin(3 * t), 2.45, .88, 0xfeedd4,
             0x854d61);
        wisp(c, 899, 33, 979, 245, 1178, 637, 1392, 546, 12 * sin(3.5 * t), 1.57, .78, 0xffebc9,
             0x956575);
        cairo_pop_group_to_source(c);
        cairo_paint_with_alpha(c, pass * .83);
        cairo_set_operator(c, CAIRO_OPERATOR_ADD);
        for (int i = 0; i < 4; i++) {
            Pt a = p.tip(i);
            double gl = enter * ramp(plane(a.x, a.y), -137, 126);
            double peak = pow(std::max(0., cos(4.1 * t - .76 * i - 2.3)), 4);
            glow(c, a.x - 8, a.y - 9, 103, gl * (.066 + .074 * peak));
            glow(c, a.x - 35, a.y - 33, 47, gl * (.044 + .043 * peak));
        }
        for (int i = 0; i < 44; i++) {
            auto q = seeds[i + 158];
            int finger = i % 4;
            double birth = 2178 + finger * 1.33 + 19 * q.b;
            double v = (n - birth) / (16 + 15 * q.c);
            if (v < 0 || v >= 1)
                continue;
            auto position = p.tip(finger);

            double x = position.x - 280 * q.a + 126 * v * (q.d - .33) - 125 * v;
            double y = position.y - 58 + 103 * q.e - 417 * v * v - 186 * v;
            double alpha = sin(3.14159 * v) * enter * ramp(plane(x, y), -208, 147) * (.67 + .32 * q.e);
            if (x < 900 && y < 287)
                alpha *= .16;
            double r = .7 + 2.76 * q.f * q.f;
            glow(c, x, y, 9 * r, .71 * alpha);
            ellipse(c, x, y, r, .93 * r, 0xffe697, alpha);
        }
        glow(c, 538, 673, 205, .048 * pass);
        glow(c, 978, 472, 264, .069 * pass);
        // Motions are rooted in Aoi's loose white hair, not the fingernails.
        for (int i = 0; i < 59; i++) {
            auto q = seeds[185 + i];
            double u = wrap(q.b + .33 * t, 1.);
            double y = 1011 - 960 * u;
            double x = (i % 4 == 0 ? 257 : 976) + 241 * q.a + 22 * sin(q.c * 9 + 6 * u) + 76 * u;
            double a = sin(u * 3.14) * (.58 + .42 * q.d) * pass;
            double r = .71 + 2.7 * q.f * q.f;
            glow(c, x, y, 10 * r, a * .66);
            ellipse(c, x, y, r, r * 1.08, 0xffe7b3, a * .89);
        }
        double phase = ramp(n, 2178, 2199);
        shine(c, 974 + 11 * sin(phase * 3), 585 - 176 * phase, .61 * pass, 1.72);
        glow(c, 1092, 527, 157, .14 * pass);
    }
    cairo_restore(c);
}
void fixedPair(C* c, Art& ren, Art& bay, Art& pair, const Pose& p) {
    double n = p.k.f, t = (n - 2122) / 24.;
    double u = ramp(n, 2135, 2168), dx = 44 * u + 2 * sin(t * 3), dy = -6 * sin(t * 4.25) + 4.5 * u;
    // Hold the actual V8 camera at its contact framing. Restore the
    // original right side, including Aoi's cheek and the sun, at that mark.
    cairo_save(c);
    camera(c, 1.077, 825, 515);
    bay.draw(c);
    cairo_push_group(c);
    pair.draw(c);
    cairo_pop_group_to_source(c);
    auto blend = cairo_pattern_create_linear(899, 190, 949, 211);
    stop(blend, 0, 0xffffff, 0.);
    stop(blend, 1, 0xffffff, 1.);
    cairo_mask(c, blend);
    cairo_pattern_destroy(blend);
    cairo_save(c);
    cairo_translate(c, dx, dy);
    ren.draw(c);

    auto line = lines[int(n)];
    if (line.gap > .005) {
        cairo_save(c);
        cairo_translate(c, 604, 487);
        cairo_rotate(c, .188);
        cairo_scale(c, 32, 32);
        cairo_move_to(c, -1.31, -.72);
        cairo_line_to(c, .96, -.62);
        cairo_line_to(c, 1.09, -.06);
        cairo_line_to(c, .70, .59);
        cairo_line_to(c, -1.32, .69);
        cairo_close_path(c);
        cairo_clip(c);
        pad(c, 0xcf9586, 1.44, .65);
        drawn(c, line, 26);
        cairo_restore(c);
    }
    tear(c, n);
    wisp(c, 622, -26, 748, 45, 832, 213, 747, 308, 8.1 * sin(2.9 * t + .7), 1.76, .76, 0xfdd1a7,
         0x261937);
    wisp(c, 591, -32, 763, 34, 732, 222, 771, 286, 7.3 * sin(3.2 * t), 1.36, .73, 0xfdc591, 0x472c40);
    cairo_restore(c);
    double a = sin(2.7 * t + .44) * 15;
    wisp(c, 1132, -19, 948, 93, 842, 330, 1032, 401, a, 1.58, .93);
    wisp(c, 1093, 225, 1099, 372, 899, 506, 1024, 682, -1.27 * a, 2.03, .9);
    wisp(c, 1319, 74, 1501, 289, 1194, 597, 1381, 769, 13 * sin(3.1 * t), 1.8, .61, 0xffebda);
    sparkle(c, t, 593, 605, 448, 330, .34);
    shine(c, 1487, 176, .52 * pow(.5 + .5 * sin(5.4 * t), 3), 1.56);
    shine(c, 1180, 307, .31 + .12 * sin(t * 4), .72);
    glow(c, 830, 567, 206, .18 + .08 * sin(3 * t));
    air(c, n, false, .87);
    cairo_restore(c);
}
