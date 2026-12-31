#pragma once
#include "gaze.hpp"
// Contact sheet #12. Register the sea separately from the eight head poses.
// Light strands at the left of the picture retain their own exposure.
void holdHorizon(C* c, Desk& d) {
    const int w = 576;
    auto plane = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, 941);
    C* v = cairo_create(plane);
    cairo_set_operator(v, CAIRO_OPERATOR_SOURCE);
    d.lift.draw(v, 7, 0, 2);
    cairo_destroy(v);
    cairo_surface_flush(plane);
    auto screen = cairo_get_target(c);
    cairo_surface_flush(screen);
    auto a = cairo_image_surface_get_data(plane), b = cairo_image_surface_get_data(screen);
    int sa = cairo_image_surface_get_stride(plane), sb = cairo_image_surface_get_stride(screen);
    for (int y = 335; y < 941; y++)
        for (int x = 0; x < w; x++) {
            double u = x + .5, t = y + .5;
            cairo_user_to_device(c, &u, &t);
            if (u < 0 || t < 0 || u >= 1280 || t >= 720)
                continue;
            auto p = b + sb * int(t) + 4 * int(u);
            auto m = a + sa * y + 4 * x;
            // Bright lit hairs belong to the moving cel. Keeper values depend
            // on the foreground rather than the former horizon height.
            double glint = fade((p[2] - 217.) / 24.) * fade((x - 182.) / 92.);
            double alpha = fade((y - 335.) / 191.) * fade((576. - x) / 166.) * (1. - glint);
            for (int h = 0; h < 4; h++)
                m[h] = int(alpha * m[h] + .5);
        }
    for (int y = 0; y < 335; y++)
        std::fill_n(a + y * sa, sa, 0);
    cairo_surface_mark_dirty(plane);
    cairo_save(c);
    cairo_set_source_surface(c, plane, 0, 0);
    cairo_paint(c);
    cairo_restore(c);
    cairo_surface_destroy(plane);
}
void firstWords(C* c, int n, int k) {
    Sound q = lines[n + 840];
    if (k == 4 || n < 143 || q.cut != 15)
        return;
    double xx[] = {958, 969, 972, 972}, yy[] = {646, 647, 672, 696}, angle[] = {.175, .135, .11, .107};
    double alpha = fade((n - 143) / 2.) * fade((201 - n) / 2.);
    if (n >= 159 && n <= 178)
        return;
    cairo_save(c);
    cairo_translate(c, xx[k], yy[k]);
    cairo_rotate(c, angle[k]);
    cairo_scale(c, 42, 42);
    cairo_push_group(c);
    pad(c, 0xd19b93, 1.5, .576);
    drawn(c, q, 33);
    cairo_pop_group_to_source(c);
    cairo_paint_with_alpha(c, alpha);
    cairo_restore(c);
}
void raise(C* c, Desk& d, int n) {
    // Timed on twos and threes. Hold against the wind, then lift through the arc
    // most quickly in the middle. Both eyes and chin are registered by the artist.
    int k = 0;
    for (int f : {10, 13, 15, 18, 20, 23, 27})
        k += n >= f;
    double t = n / 24.;
    double dx[] = {0, 5, 3, 1, 2, 0, 1, 0}, dy[] = {-9, 11, 4, 3, -8, 5, 2, 2};
    direction::frameShot(c, n + 840);
    d.lift.draw(c, k, dx[k], dy[k]);
    holdHorizon(c, d);
    double x[] = {310, 331, 338, 334, 341, 354, 382, 403};
    double a = sin(4 * t), r = ramp(n, 7, 29);
    // Air starts moving again before the heavier strands catch up.
    wisp(c, x[k] + 218, -28, 310 + 71 * r, 102, 56 + 68 * r, 392, 271 + 63 * r, 604 - 80 * r, 32 * a,
         1.9, .80);
    wisp(c, x[k] + 140, -30, 209 + 70 * r, 257, 78 + 115 * r, 487, 476 - 134 * r, 775 - 85 * r,
         32 * sin(4 * t - 1.64), 1.6, .83);
    double hx[] = {444, 451, 456, 462, 467, 483, 483, 494}, hy[] = {56, 52, 51, 46, 47, 49, 52, 54};
    double xx = hx[k] * F / 591, yy = hy[k] * V / 332.5;
    shine(c, xx, yy - 2, pow(std::max(0., cos(3 * (t - .56))), 6), .87);
    sparkle(c, t, 13, 764, 199, 136, .14);
    dust(c, t, 0, .93);
    if (n < 10) {
        rgba(c, 0xfff5de, .018 * (10 - n) / 4);
        cairo_paint(c);
    }
}
// The small wet edge catches light when he recognises that she can see him.
void inhale(C* c, Desk& d, int n) {
    double t = (n - 33) / 24.;
    direction::frameShot(c, n + 840);
    d.ren.draw(c);
    if (n < 44) {
        cairo_save(c);
        cairo_push_group(c);
        d.breath.draw(c, n < 37 ? 0 : (n < 39 ? 1 : (n < 42 ? 2 : 3)), -3, -2);
        cairo_pop_group_to_source(c);
        cairo_translate(c, 789, 665);
        cairo_scale(c, 141, 102);
        auto matte = cairo_pattern_create_radial(0, 0, 0, 0, 0, 1);
        stop(matte, 0, 0xffffff);
        stop(matte, .61, 0xffffff);
        stop(matte, 1, 0xffffff, 0.);
        cairo_mask(c, matte);
        cairo_pattern_destroy(matte);
        cairo_restore(c);
    }
    double u = ramp(n, 32, 51);
    double ra = .52 + .48 * cos(t * 7.4);
    shine(c, 574 + 73 * u, 357 + 6 * u, .53 * ra, 1.33);
    shine(c, 949 + 32 * u, 407 + 7 * u, .51 * (1. - ra), 1.12);
    ellipse(c, 616 + 15 * u, 358 + 1.8 * u, 11, 1.5, 0xfff7e2, .72, .073);
    sparkle(c, t, 1102, 674, 233, 179, .43);
    // Loose white threads on the near plane, in front of the boy.
    for (int i = 0; i < 3; i++) {
        double f = 35 * sin(3.2 * t + i * .88);
        wisp(c, 1619 + 23 * i, -52, 1433, 104, 1234 + i * 48, 549, 1452 + i * 16, 786, f, 2.6,
             .45 - i * .08);
    }
    dust(c, t, 1, .78);
}
void memory(C* c, Desk& d, int n) {
    double t = (n - 54) / 24.;
    direction::frameShot(c, n + 840);
    d.past.draw(c);
    // His recollection starts with her lips still together. Replace only her
    // smile and cheek muscles, then cut back before he can finish the memory.
    if (n < 64) {
        cairo_save(c);
        cairo_push_group(c);
        d.smile.draw(c, n < 57 ? 0 : (n < 59 ? 1 : (n < 61 ? 2 : 3)), -3, 3);
        cairo_pop_group_to_source(c);
        cairo_translate(c, 1000, 630);
        cairo_scale(c, 202, 110);
        auto matte = cairo_pattern_create_radial(0, 0, 0, 0, 0, 1);
        stop(matte, 0, 0xffffff);
        stop(matte, .62, 0xffffff);
        stop(matte, 1, 0xffffff, 0);
        cairo_mask(c, matte);
        cairo_pattern_destroy(matte);
        cairo_restore(c);
    }
    sparkle(c, t, 223, 548, 193, 210, .68);
    shine(c, 759 + 35 * t, 396, .85 * ramp(n, 53, 61), 1.32);
    shine(c, 1197 + 56 * t, 395, .55 * ramp(n, 54, 69), 1.11);
    double a = 31 * sin(4 * t + .52);
    wisp(c, 680, -10, 485, 134, 177, 572, 491, 484, a, 1.55, .84);
    wisp(c, 1271, -40, 1478, 153, 1534, 318, 1738, 307, 1.65 * a, 1.66, .80, 0xb08265, 0x22233a);
    wisp(c, 623, -30, 333, 135, 539, 656, 236, 587, 37 * sin(4 * t - .35), 1.88, .83, 0xf8e3b8);
    glow(c, 417, 79, 498, .13 + .07 * ramp(n, 54, 64));
    // A hard cut out of the memory. Keep the iris centres in register.
    if (n < 58) {
        rgba(c, 0xfff9eb, .33 * (1 - ramp(n, 53, 58)));
        cairo_paint(c);
    }
}
// Eye socket and iris on separate cels. The lid is the occluder, the iris tracks
// two short saccades and the reflected pinlights stay on the wet cornea.
void eye(C* c, Desk& d, bool right, double dx, double dy, double catchlight) {
    const double x = right ? 1161 : 799, y = right ? 359 : 358;
    cairo_save(c);
    if (right) {
        cairo_move_to(c, 1097, 347);
        cairo_curve_to(c, 1134, 287, 1238, 312, 1265, 371);
        cairo_curve_to(c, 1262, 403, 1207, 414, 1120, 401);
        cairo_curve_to(c, 1108, 395, 1097, 375, 1097, 347);
    } else {
        cairo_move_to(c, 728, 341);
        cairo_curve_to(c, 759, 291, 842, 301, 862, 348);
        cairo_curve_to(c, 870, 375, 862, 396, 842, 400);
        cairo_curve_to(c, 816, 410, 767, 409, 753, 397);
        cairo_curve_to(c, 730, 376, 726, 354, 728, 341);
    }
    cairo_close_path(c);
    cairo_clip(c);
    // Prepare only the narrow bit of sclera uncovered by the moving iris.
    cairo_save(c);
    cairo_translate(c, x, y);
    cairo_scale(c, 50.1, 60.5);
    cairo_arc(c, 0, 0, 1, 0, TAU);
    cairo_clip(c);
    auto white = cairo_pattern_create_linear(0, -.96, 0, .93);
    stop(white, 0, 0x654b52);
    stop(white, .24, 0xac8e98);
    stop(white, .46, right ? 0xc9a8b1 : 0xd3afb4);
    stop(white, 1, right ? 0xd4b1b7 : 0xd8b0b4);
    cairo_set_source(c, white);
    cairo_paint(c);
    cairo_pattern_destroy(white);
    cairo_restore(c);
    // Replay the painted iris, clipped inside the socket. Revealed edge under
    // the lid is reconstructed as a shadow, so no brow can enter the socket.
    cairo_save(c);
    cairo_translate(c, x + dx, y + dy);
    cairo_scale(c, 48.5, 58.3);
    cairo_arc(c, 0, 0, 1, 0, TAU);
    cairo_clip(c);
    cairo_scale(c, 1. / 48.5, 1. / 58.3);
    cairo_translate(c, -x, -y);
    rgba(c, 0x372736);
    cairo_paint(c);
    cairo_rectangle(c, x - 51, 312, 103, 95);
    cairo_clip(c);
    d.now.draw(c);
    cairo_restore(c);
    auto shadow = cairo_pattern_create_linear(0, 310, 0, 359);
    stop(shadow, .01, 0x362137, .28);
    stop(shadow, 1., 0x48313d, 0.);
    cairo_set_source(c, shadow);
    cairo_paint(c);
    cairo_pattern_destroy(shadow);
    shine(c, x + 19 + dx * .22, y + 6, .40 * catchlight, .86);
    cairo_restore(c);
}
// Expose an eyelid drawing over the resting face. The forehead, cheeks, mouth,
// loose hair, beach and the other actor keep their own independent exposures.
void blink(C* c, Desk& d, int pose) {
    for (int side = 0; side < 2; ++side) {
        cairo_save(c);
        cairo_push_group(c);
        d.lid.draw(c, pose, -2, 1);
        auto panel = cairo_pop_group(c);
        cairo_set_source(c, panel);
        cairo_translate(c, side ? 1187 : 785, 351);
        cairo_scale(c, side ? 151 : 125, 96);
        auto mask = cairo_pattern_create_radial(0, 0, 0, 0, 0, 1);
        stop(mask, 0, 0xffffff);
        stop(mask, .74, 0xffffff);
        stop(mask, 1., 0xffffff, 0.);
        cairo_mask(c, mask);
        cairo_pattern_destroy(mask);
        cairo_pattern_destroy(panel);
        cairo_restore(c);
    }
}
void contact(C* c, Desk& d, int n) {
    double t = (n - 54) / 24.;
    direction::frameShot(c, n + 840);
    d.now.draw(c);
    double lean = 0, low = 0;
    if (n < 116) {
        inspect(c, d, n + 840, 0, true);
    } else {
        int lookDown = 0;
        if (n >= 191)
            lookDown = 1;
        if (n >= 194)
            lookDown = 2;
        if (n >= 197)
            lookDown = 3;
        if (n >= 201)
            lookDown = 4;
        cairo_save(c);
        auto split = cairo_pattern_create_linear(331, 0, 446, 0);
        stop(split, 0, 0xffffff, 0.);
        stop(split, 1, 0xffffff, 1.);
        cairo_push_group(c);
        if (n < 119) {
            d.small.draw(c, 0, 1, 8);
            lean = .11;
        } else if (n < 122) {
            d.nod.draw(c, 0);
            lean = .38;
        } else if (n < 124) {
            d.small.draw(c, 1, -23, 7);
            lean = .71;
        } else if (n < 127) {
            d.arc.draw(c, 0, 0, 12);
            lean = 1.08;
        } else if (!lookDown) {
            d.nod.draw(c, 1);
            lean = 1.;
        } else {
            d.down.draw(c, lookDown - 1);
            lean = .38 - .08 * lookDown;
            low = lookDown * .25;
        }
        cairo_pop_group_to_source(c);
        cairo_mask(c, split);
        cairo_pattern_destroy(split);
        cairo_restore(c);
        if (!lookDown)
            inspect(c, d, n + 840, n < 119 ? 1 : n < 122 ? 2 : n < 124 ? 3 : n < 127 ? 4 : 5);
        if (n > 134)
            firstWords(c, n, lookDown);
    }
    double a = sin(t * 3.55 - .27) * 24 + 9 * sin(t * 6.61) + 36 * lean;
    // Wisps cross in front of the shoulder and ear. The tips lag behind the head.
    double swing = 32 * sin(t * 2.99 + .54) - 22 * ramp(n, 126, 141);
    wisp(c, 636 + 56 * lean, -12, 385 + 71 * lean, 119, 313, 534 + 72 * low, 598, 702 + 41 * low, a,
         1.88, .76);
    wisp(c, 579 + 16 * lean, -10, 490 + 23 * lean, 238, 71 + 67 * lean, 382, 392, 558, swing, 1.69, .91);
    wisp(c, 612 + 49 * lean, -25, 544 + 80 * lean, 46, 136, 504, 476, 776, 24 * sin(t * 3.8 + 1.), 1.22,
         .62);
    wisp(c, 1406 + 31 * lean, 259 + 79 * lean, 1381, 420, 1127 - 68 * lean, 741, 1388 - 127 * lean, 919,
         21 * sin(t * 3.1 - .44), 1.75, .58, 0xfadbdb, 0x986c80);
    sparkle(c, t, 173, 604, 223, 152, .32);
    if (n < 190)
        shine(c, 1494 + 12 * lean, 203 + 109 * lean, pow(std::max(0., cos(3.1 * (t - .95))), 8) * .45,
              1.42);
    dust(c, t, 2, .64 + .13 * ramp(n, 89, 153));
}
