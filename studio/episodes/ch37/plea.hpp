#pragma once
// The first tear has already crossed the jaw before the insert of the hand.
// Retain its thin wet track. A second bead gathers and follows it in the pause.
void salt(C* c, int n) {
    double f = n - 2208, t = f / 24.;
    auto k = sheet.pose(n);
    double pressure = renAction().sample(direction::frame(n))[1];
    double bead = ramp(f, 9, 20);
    double v = sat((f - 15) / 28.);
    double run = 19 * bead + 162 * v * v + 42 * ramp(f, 28, 40);
    double glint = pow(.5 + .5 * cos(10 * t + .4), 5);
    auto p = [&](double d) {
        return P{654. - .362 * d + .00085 * d * d - 3.25 * sin(d * .046) * ramp(d, 0, 145.) +
                     1.7 * sin(d * .082) - 7 * k.v[2] * ramp(d, 110, 252),
                 376. - pressure * .42 * ramp(d, 76., 0.) + d + 21 * k.v[2] * ramp(d, 133., 285.)};
    };
    auto track = [&](double length, int colour, double width, double alpha, double dx) {
        for (int i = 0; i <= 36; i++) {
            auto q = p(i * length / 36.);
            if (!i)
                cairo_move_to(c, q.x + dx, q.y);
            else
                cairo_line_to(c, q.x + dx, q.y);
        }
        stroke(c, colour, width, alpha);
    };
    // The trail ends short of the contour and vanishes into reflected light.
    track(294, 0xa45856, 3.2, .104, 1.2);
    track(284, 0xffe7ca, 1.11, .31, 0);
    if (bead > .001) {
        auto q = p(run);
        track(run, 0x944239, 4.21, .21 * bead, 1.);
        track(run, 0xffc696, 3.38, .42 * bead, 0);
        track(run, 0xfff2e2, 1.44, .74 * bead, -1.43);
        track(run * .84, 0xfff9ee, .81, .32 * bead, 1.34);
        double w = 3.6 + 2.37 * bead - .92 * v, ht = 5.3 + 4.8 * bead + 2.7 * v;
        double a = bead * (.58 + .38 * glint);
        ellipse(c, q.x + 1.1, q.y + 1.55, w + 1, ht * .74, 0x8d4340, .49 * bead, -.11);
        ellipse(c, q.x, q.y, w, ht * .84, 0xffdbbf, .64 * bead, -.08);
        ellipse(c, q.x + .37, q.y - 1.4, .82 * w, ht * .66, 0xae7269, .78 * bead, -.08);
        ellipse(c, q.x - .56, q.y + 2., .64 * w, ht * .35, 0xffe4bb, .90 * bead, -.08);
        ellipse(c, q.x - 1.39, q.y + 2.6, .44 * w, ht * .21, 0xfffaff, .98 * bead, -.16);
        ellipse(c, q.x + 2.28, q.y - 4., 1.02, 1.65, 0xffefeb, .87 * bead, .22);
        shine(c, q.x - 2, q.y + 3, a * .61, .95);
        glow(c, q.x, q.y + 2, 21, .42 * a);
    }
    double line = sin(3.64 * t);
    shine(c, 664 + 27 * line, 372 + 3 * line - .46 * pressure, .49 + .32 * glint, 1.38);
    shine(c, 1009 + 11 * cos(4 * t), 428 - pressure * .44, .46 - .22 * line, 1.02);
}
void pleaShot(C* c, Art& a, Art& sky, int n) {
    double f = n - 2208, t = f / 24.;
    double inhale = ramp(f, 0, 6), rush = ramp(f, 6, 18), stop = ramp(f, 18, 26);
    double insist = ramp(f, 27, 35), wait = ramp(f, 35, 43);
    // Lock the sun, water and foreground to one camera for all 44 frames.
    cairo_save(c);
    direction::frameShot(c, n);
    sky.draw(c);
    double dx = -14 * inhale + 37 * rush - 8 * stop + 18 * insist - 5 * wait;
    double dy = -11 * inhale + 13 * rush + 7 * stop - 9 * insist + 11 * wait;
    {
        studio::Layer actor(c);
        cairo_translate(c, dx, dy);
        cairo_translate(c, 318, 796);
        cairo_rotate(c, -.008 * inhale + .021 * rush - .008 * stop + .007 * wait);
        cairo_translate(c, -318, -796);
        a.draw(c);
        directEyes(c, a, n, Head::Plea);
        perform(c, a, {818, 643, .091, 67, 0xdb9c85, 0, 0}, n);
        salt(c, n);
        wisp(c, 826, -59, 721, 170, 528, 244, 571, 416, 7 * sin(t * 4.39), 1.41, .71, 0x222036,
             0x65313c);
        wisp(c, 948, -27, 895, 169, 828, 272, 677, 330, 14 * sin(t * 4.57), 1.43, .82, 0x271f30,
             0x542c3d);
        wisp(c, 993, -43, 1165, 86, 1287, 244, 1137, 436, 18 * cos(3.7 * t), 1.4, .9, 0xffc493,
             0x713f43);
    }
    glow(c, 1228, 562, 139, .15 + .07 * sin(4 * t));
    sparkle(c, t, 1053, 612, 210, 218, .31);
    dust(c, t, 1, .71);
    cairo_restore(c);
}
