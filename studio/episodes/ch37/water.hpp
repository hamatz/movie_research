#pragma once
double beachTime(double t) {
    return t <= 11.5 ? t : t < 35. ? 11.5 : t - 23.5;
}
void sea(C* c, int j, double t) {
    double horizon = 0, xmin = 0, xmax = W;
    switch (j) {
    case 0:
        horizon = 389;
        xmin = 472;
        xmax = 601;
        break;
    case 1:
        horizon = 300;
        xmin = 712;
        xmax = 1010;
        break;
    case 2:
        horizon = 452;
        xmax = 470;
        break;
    case 4:
        horizon = 218;
        xmin = 475;
        xmax = 664;
        break;
    case 7:
        horizon = 491;
        xmax = 244;
        break;
    case 9:
        horizon = 373;
        xmin = 779;
        xmax = 1000;
        break;
    case 10:
        horizon = 440;
        xmax = 282;
        break;
    case 13:
        horizon = 394;
        xmin = 844;
        break;
    case 14:
        horizon = 326;
        xmin = 511;
        break;
    case 15:
        horizon = 266;
        xmax = 384;
        break;
    case 17:
        horizon = 438;
        break;
    case 21:
        horizon = 235;
        xmin = 878;
        break;
    case 37:
        horizon = 344;
        xmin = 568;
        xmax = 743;
        break;
    case 38:
        horizon = 145;
        xmin = 529;
        xmax = 653;
        break;
    case 39:
        horizon = 380;
        xmin = 966;
        break;
    case 41:
        horizon = 256;
        xmin = 927;
        break;
    default:
        break;
    }
    if (horizon > 0) {
        for (int i = 0; i < (j == 17 ? 460 : 154); i++) {
            auto a = seeds[i];
            double x = xmin + (xmax - xmin) * a.a + 8 * sin(t * 1.35 + a.b * 12);
            double y =
                horizon + a.b * (j == 14 ? 127 : (H - horizon) * .93) + 3 * cos(1.88 * t + a.a * 8);
            double l = pow(std::max(0., cos(t * (1.25 + 3.33 * a.d) + a.c * 17)), 9);
            if (l < .05)
                continue;
            cairo_save(c);
            cairo_translate(c, x, y);
            cairo_scale(c, 2.25, .72);
            glow(c, 0, 0, 6 + 6 * a.d, .71 * l);
            rgba(c, 0xffffec, .78 * l);
            dot(c, 0, 0, 1.27 + a.b * 1.41);
            cairo_restore(c);
        }
    }
    if (j == 4 || j == 5) {
        for (int i = 0; i < 260; i++) {
            auto a = seeds[i];
            double u = wrap((t - 10.3) * .58 + a.b, 1.);
            double y = (j == 4 ? 216 : 393) - (j == 4 ? 516 : 963) * u * (1. - u) + 118 * a.d;
            double x = (j == 4 ? 749 : 453) + 553 * a.a - 109 * u;
            double r = (1 + 2.7 * a.f) * (j == 5 ? 1.67 : 1);
            if (j == 4 && x < 995 && y > 232)
                continue;
            rgba(c, 0xffffff, .65 * sin(u * 3.14));
            dot(c, x, y, r);
            rgba(c, 0xa1c1d4, .8);
            dot(c, x, y + r * .27, r * .57);
        }
    }
}
void timeLock(C* c, Surface* screen, double t) {
    if (t < 11.5 || t >= 35.)
        return;
    cairo_surface_flush(screen);
    auto data = cairo_image_surface_get_data(screen);
    for (int y = 0; y < H; y++) {
        auto pixel = data + y * cairo_image_surface_get_stride(screen);
        for (int x = 0; x < W; x++, pixel += 4) {
            int l = (pixel[2] * 54 + pixel[1] * 183 + pixel[0] * 19) >> 8;
            unsigned char b = std::min(255, 5 + (l * 252 >> 8));
            pixel[0] = b;
            pixel[1] = b;
            pixel[2] = b;
        }
    }
    cairo_surface_mark_dirty(screen);
    double dt = t - 11.5;
    if (dt < .5) {
        rgba(c, 0xffffff, .54 * exp(-dt * 11));
        cairo_paint(c);
        rgba(c, 0xeaeaea, .61 * exp(-dt * 7));
        cairo_set_line_width(c, 2.5);
        cairo_arc(c, 747, 310, 102 + dt * 2290, 0, TAU);
        cairo_stroke(c);
    }
}
void embers(C* c, int j, double t) {
    double xx = 0, yy = 0, spread = 0;
    switch (j) {
    case 0:
        xx = .70;
        yy = .59;
        spread = .30;
        break;
    case 1:
        xx = .40;
        yy = .6;
        spread = .22;
        break;
    case 2:
        xx = .77;
        yy = .66;
        spread = .35;
        break;
    case 3:
        xx = .77;
        yy = .65;
        spread = .29;
        break;
    case 4:
        xx = .61;
        yy = .57;
        spread = .18;
        break;
    case 6:
        xx = .51;
        yy = .73;
        spread = .29;
        break;
    case 7:
        xx = .76;
        yy = .83;
        spread = .59;
        break;
    case 8:
        xx = .51;
        yy = .85;
        spread = .81;
        break;
    case 9:
        xx = .927;
        yy = .84;
        spread = .31;
        break;
    case 10:
        xx = .78;
        yy = .95;
        spread = .42;
        break;
    case 11:
        xx = .5;
        yy = .81;
        spread = .48;
        break;
    case 36:
        xx = .39;
        yy = .58;
        spread = .44;
        break;
    case 37:
        xx = .647;
        yy = .57;
        spread = .12;
        break;
    case 38:
        xx = .81;
        yy = .75;
        spread = .42;
        break;
    case 39:
        xx = .947;
        yy = .78;
        spread = .29;
        break;
    default:
        return;
    }
    bool stop = t >= 11.5 && t < 35.;
    double clock = beachTime(t) * .212 + (t - beachTime(t)) * .153;
    int n = (j == 3 || j == 6) ? 12 : stop ? 91 : 35;
    cairo_save(c);
    cairo_set_operator(c, CAIRO_OPERATOR_ADD);
    for (int i = 0; i < n; i++) {
        auto a = seeds[i];
        double u = wrap(a.a + clock * (.72 + .57 * a.f), 1.);
        double x = W * (xx + spread * (a.c - .5) + u * .067) + 20 * sin(u * 6 + a.b * 8);
        double y = H * (yy - .81 * u + (a.e - .5) * .25);
        double r = 1.03 + 2.45 * a.d * a.d;
        double vis = fade(u * 9.5) * fade((1 - u) * 6) * (.75 + .24 * cos(t * 3.91 + a.c * 52));
        if (i % 13 == 1)
            r *= 1.32;
        if (!stop && j == 7 && x < 900 && y > 168 && y < 585)
            vis *= .26;
        if (stop) {
            cairo_set_operator(c, CAIRO_OPERATOR_OVER);
            auto halo = cairo_pattern_create_radial(x, y, 0, x, y, r * 5.6);
            cairo_pattern_add_color_stop_rgba(halo, 0, 1, .5, .04, vis * .86);
            cairo_pattern_add_color_stop_rgba(halo, .42, 1, .62, .15, vis * .27);
            cairo_pattern_add_color_stop_rgba(halo, 1, 1, .59, .12, 0);
            cairo_set_source(c, halo);
            dot(c, x, y, r * 5.6);
            cairo_pattern_destroy(halo);
            rgba(c, 0xffbd55, vis * .95);
            dot(c, x, y, r * 1.32);
            cairo_set_operator(c, CAIRO_OPERATOR_ADD);
        }
        glow(c, x, y, r * 6.5, .77 * vis);
        rgba(c, 0xffebbb, vis);
        dot(c, x, y, r * .81);
    }
    if (j == 6)
        glow(c, 597, 391, 70, .32 + .22 * sin(t * 5.67));
    cairo_restore(c);
}
