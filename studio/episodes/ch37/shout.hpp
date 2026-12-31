#pragma once
// 218–249. Photograph Ren over the locked plate. Coordinates are at 1672px.
// In the original drawing Aoi's out-of-focus wisps cross his far shoulder.
// Derive a soft holdout only in this small overlap. The hair is peach and
// the sea behind it blue. Do not move a rectangle of sea with either actor.
struct Foreground {
    S* room = cairo_image_surface_create(CAIRO_FORMAT_A8, 1672, 941);
    Foreground(Art& bay) {
        Raster src(bay.s);
        cairo_surface_flush(room);
        for (int y = 0; y < 941; y++) {
            auto row = cairo_image_surface_get_data(room) + y * cairo_image_surface_get_stride(room);
            for (int x = 0; x < 1672; x++) {
                double a = 1.;
                if (x >= 648 && y >= 514 && x < 1040) {
                    auto q = src.read(x + .5, y + .5);
                    // The unblurred silhouette is solid. Continue the airborne
                    // strands with their soft original lens blur outside it.
                    double edge = 951 - .63 * (y - 679) + .00092 * (y - 699) * (y - 699);
                    double core = ramp(x - edge, -12, 8);
                    double gold = ramp(q.r - q.b, -34, 50) * ramp(q.r, 123, 219);
                    double w = ramp(y, 528, 621) * ramp(x, 649, 685);
                    a -= w * max(core, gold);
                }
                row[x] = (unsigned char)(.5 + 255 * a);
            }
        }
        cairo_surface_mark_dirty(room);
    }
    ~Foreground() { cairo_surface_destroy(room); }
};
// Body sits just in front of the focal plane. The lens and its centre do not
// move. Approach is projected at the shoulder, with a short recoil for air.
struct Lean {
    double x, y, z, pitch;
};
Lean lean(int n) {
    double air = ramp(n, 218, 223), reach = ramp(n, 222, 231), settle = ramp(n, 231, 249);
    double tip = ramp(n, 223, 232), release = ramp(n, 234, 249);
    double depth = -4 * air + 42 * reach - 14 * settle;
    return {-9 * air + 46 * reach - 17 * settle, -6 * air + 7 * reach + 10 * settle,
            1120. / (1120. - depth), -.006 * air + .026 * tip - .008 * release};
}
void actor(C* c, Art& ren, int n) {
    double t = (n - 218) / 24.;
    const auto a = lean(n);
    studio::Layer layer(c);
    cairo_translate(c, 349 + a.x, 751 + a.y);
    cairo_scale(c, a.z, a.z);
    cairo_rotate(c, a.pitch);
    cairo_translate(c, -349, -751);
    ren.draw(c);
    // Same eyes, voice exposures and projected jaw as the previous take.
    directEyes(c, ren, n, Head::Call);
    perform(c, ren, {610., 590., .097, 57., 0xc78876, 0., 0.}, n);
    double k = pow(.5 + .5 * cos(t * 8 - .63), 2);
    shine(c, 616, 410, .37 + .55 * k, 1.09);
    shine(c, 796, 431, .68 - .39 * k, .91);
    shine(c, 587, 392, .61 - .29 * k, .67);
    double lag = ramp(n, 224, 229) - ramp(n, 229, 237);
    wisp(c, 706, -32, 599, 136, 546, 300, 556, 379, 6 * sin(5 * t) - 3 * lag, 1.67, .77, 0x251e32,
         0x641d31);
    wisp(c, 889, -34, 938, 66, 1005, 231, 884, 353, 16 * sin(3 * t + .6) - 14 * lag, 1.55, .68, 0xffcea2,
         0x4e3644);
    wisp(c, 336, -27, 276, 165, 159, 128, 123, 314, 11 * sin(4 * t) - 9 * lag, 1.55, .74, 0x242037,
         0xf8976c);
}
void shout(C* c, Art& ren, Art& bay, Foreground& foreground, int n) {
    // Fixed field also leaves bleed beyond the left edge of his sleeve.
    cairo_save(c);
    direction::frameShot(c, n);
    bay.draw(c);
    glow(c, 1443, 328, 175, .112);
    cairo_push_group(c);
    actor(c, ren, n);
    cairo_pop_group_to_source(c);
    cairo_mask_surface(c, foreground.room, 0, 0);
    cairo_restore(c);
}
