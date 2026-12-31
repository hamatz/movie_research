#pragma once
// The metre-high surf is gone. A very thin rim of water slips over wet
// sand on either side of the figures. Frozen world time is a single sample.
double framing(int n) {
    return n < 324 ? 1.014 : 1.267 + .245 * ramp(n, 508, 657);
}
struct Swash {
    double t;
    // Approx. 460 source pixels/m on the actors' plane. A two-centimetre
    // shallow front travels at sqrt(gh), strongly foreshortened in Y.
    double lip(double x, double time) const {
        const double speed = sqrt(9.81 * .021) * 460 * .224;
        double phase = x * .019 + time * 1.7;
        // Begin at the inshore edge of the foam. Keep this advancing
        // tongue of water on the sand side of the existing backwash.
        double crest = 9 * sin(.007 * x - 1.4 * time) + 3.2 * sin(phase) +
                       1.53 * sin(x * .074 + 2.2 * time) + .86 * cos(.11 * x + 5.1 * time) +
                       .77 * sin(.182 * x + 3 * time);
        return 842 + speed * time + (.28 + .72 * ramp(time, 0, .92)) * crest;
    }
    double edge(double x) const { return x < 600 ? ramp(x, 435, 284) : ramp(x, 1180, 1323); }
    void water(C* c, double x0, double x1) const {
        // Narrow shadow under a translucent ridge, with broken lines of light.
        for (int pass = 0; pass < 5; pass++) {
            for (double x = x0; x < x1; x += 6) {
                double env = edge(x), l = lip(x, t);
                double wave = (.56 + .21 * sin(x * .074 + t * 4) + .18 * sin(x * .144 + t * 5) +
                               .05 * cos(x * .39 + t * 6));
                double patch = .68 + .18 * sin(x * .017 + t * 3) + .14 * cos(x * .022 + t * 2);
                double h = env * (2.2 + 7.8 * wave) * patch;
                if (env <= .001)
                    continue;
                double levels[] = {2.4, 0, -h * .38, -h * .93, -h * 1.63};
                const double width[] = {2.6, 1.8, h * .78 + 2, .89 + 1.22 * wave, 1.22};
                const int col[] = {0x766386, 0xffdead, 0xb4a9cd, 0xfff3dc, 0xffc7ab};
                const double alpha[] = {.74, .54, .59, .78 * (.36 + .64 * wave), .27 * wave};
                double ref = l + levels[pass];
                cairo_move_to(c, x, ref);
                cairo_line_to(c, x + 3, lip(x + 3, t) + levels[pass]);
                cairo_line_to(c, x + 6, lip(x + 6, t) + levels[pass]);
                stroke(c, col[pass], width[pass], alpha[pass] * env * patch);
            }
        }
        for (int i = 0; i < 420; i++) {
            auto a = seeds[i];
            double x = x0 + a.a * (x1 - x0) + 4.3 * sin(t * 2.41 + a.e * 6.28);
            double l = lip(x, t);
            double sw = pow(.5 + .5 * cos(5 * t + 13 * a.d), 3);
            double band = .5 + .24 * sin(x * .061 + 3 * t) + .26 * cos(x * .028 + 5 * t);
            double y = l - 1 - a.c * (2.5 + 11 * band) - 1.7 * sin(7 * t + a.a * 92);
            double e = edge(x) * (.39 + .61 * sw) * (.45 + .55 * band);
            double r = .47 + 1.51 * a.b;
            ellipse(c, x, y, r * (1.35 + a.f), r * .8, 0xffe6da, .86 * e);
            if (sw > .49) {
                ellipse(c, x, y - r * .43, r, r * .58, 0xffffe0, e);
                glow(c, x, y, 5 * r, .57 * e);
            }
        }
    }
    void skip(C* c, double sx, double born, double vx, double vy, double r, double op) const {
        // Project the brief ballistic arc from the moving foam. The specular
        // rims, refracted horizon and reflection stay with each bead.
        double dt = t - born;
        if (dt < 0)
            return;
        constexpr double g = 9.81 * 460;
        double x = sx + vx * dt, base = lip(sx, born) - 4;
        double up = vy * dt - .5 * g * dt * dt;
        if (up <= 0)
            return;
        double y = base - up;
        double a = op * ramp(up, 0, 3.2);
        double aspect = 1. + .29 * pow((vy - g * dt) / vy, 2);
        ellipse(c, x, base + .38 * up, 2.2 * r, .44 * r, 0xffdcaf, .33 * a);
        ellipse(c, x, y, r, r * aspect, 0xffe8c9, a, -.13);
        ellipse(c, x + .05 * r, y - .04 * r, r * .78, r * .69, 0x866f94, a * .84);
        ellipse(c, x + .24 * r, y + .5 * r, r * .58, r * .23, 0xffdcad, a, -.24);
        ellipse(c, x - .33 * r, y - .45 * r, r * .58, r * .33, 0xfffce3, a, -.48);
        glow(c, x - .32 * r, y - r * .51, 4.35 * r, a * .47);
    }
    void draw(C* c) const {
        water(c, -10, 441);
        water(c, 1178, 1680);
        for (int i = 0; i < 110; i++) {
            auto a = seeds[i];
            double x = i < 37 ? 40 + 245 * a.d : 1275 + 375 * a.d;
            skip(c, x, a.a * 1.36 - .11, 32 - 85 * a.f, 106 + 223 * a.b, .62 + 1.06 * a.c,
                 .6 + .22 * a.e);
        }
        // A small group is still in the air on frame 276. These are seen
        // from the other side in the insert, just after the eye close-up.
        skip(c, 1365, .937, -66, 655, 2.05, .93);
        skip(c, 1394, .954, -62, 562, 3.87, .98);
        skip(c, 1402, .986, 7, 400, 1.88, .94);
    }
};
// Reflection is broken by capillary ripples into short, irregular strokes.
// Restricted to water, with a broad intensity peak in the path of the sun.
void glint(C* c, double t) {
    cairo_save(c);
    cairo_set_operator(c, CAIRO_OPERATOR_ADD);
    for (int i = 0; i < 460; i++) {
        auto p = seeds[i];
        double x = i < 330 ? 14 + 399 * p.a : 1154 + 531 * p.a;
        double y = 540 + 272 * p.b;
        double depth = 1. + (y - 570) / 224.;
        double theta = t * (3.15 + p.d * 2.55) + p.b * 77 + p.e * 2;
        x += depth * (3.1 * sin(theta * .6) + 1.3 * cos(theta * 1.3));
        y += depth * 1.4 * cos(theta) + .6 * sin(theta * .7);
        double lum = pow(max(0., cos(theta)), 5) * (.25 + .38 * p.f);
        if (lum < .02)
            continue;
        double radius = depth * (1.3 + 4.8 * p.c);
        double sun = exp(-pow((x - 233.) / 76., 2));
        lum *= .77 + sun * .73;
        cairo_save(c);
        cairo_translate(c, x, y);
        cairo_rotate(c, .064 * p.d - .032);
        cairo_scale(c, 1., .34);
        glow(c, 0, 0, 2.98 * radius, lum * .7);
        ellipse(c, 0, 0, radius, .62 + .97 * p.f, 0xffe9cb, lum);
        ellipse(c, radius * .42, 1.4, radius * .44, .65, 0xffcca0, lum * .68);
        cairo_restore(c);
    }
    cairo_restore(c);
}
void seaside(C* c, Art& shore, int n) {
    double t = beachTime(n / 24.);
    cairo_save(c);
    camera(c, framing(n), 809, 550);
    shore.draw(c);
    glint(c, t);
    Swash{t - 250 / 24.}.draw(c);
    // Two strands of hair lag in the last breath of wind.
    double gust = 12. * sin(3.8 * t);
    wisp(c, 877, 466, 968, 417, 1004, 531, 1078, 500, gust, 1.3, .77);
    wisp(c, 886, 459, 988, 438, 994, 526, 1052, 527, .58 * gust, 1.17, .76);
    cairo_restore(c);
}
// Begin on the location of the pupil in the previous cut. A short optical
// pullback shows the scale of the drop and its reflection. No new clock
// starts here. Hold the last half-second completely still, including glints.
void insert(C* c, Art& beads, int n) {
    double back = 1. - ramp(n, 372, 428);
    cairo_save(c);
    cairo_translate(c, -155 * back, 40 * back);
    camera(c, 1.013 + .273 * back, 970, 405);
    beads.draw(c);
    cairo_restore(c);
}
