#pragma once
// Four exposures from Aoi's existing actor. Sample a single cel in the
// registration space used by Ren. The falling gaze precedes the voice.
struct Portrait : Art {
    Portrait(Art& source, int n) : Art("aoi/gaze_down.png", 1, 1) {
        C* c = cairo_create(s);
        cairo_set_operator(c, CAIRO_OPERATOR_SOURCE);
        source.draw(c, n);
        cairo_destroy(c);
        cairo_surface_flush(s);
    }
};
void apology(C* c, Desk& d, int n) {
    static Portrait hesitate(d.down, 0), lower(d.down, 1), sorry(d.down, 2);
    int pose = n < 2257 ? 0 : n < 2260 ? 1 : n < 2263 ? 2 : 3;
    Art* poses[] = {&d.now, &hesitate, &lower, &sorry};
    Mark marks[] = {{989, 638, .046, 43, 0xd29c94, 0, 0},
                    {970, 646, .137, 41, 0xd29c94, 0, 0},
                    {973, 672, .119, 41, 0xd29c94, 0, 0},
                    {972, 696, .117, 41, 0xd29c94, 0, 0}};
    double f = n - 2252, t = f / 24., wind = sin(4.1 * t + 1.04);
    double away = ramp(f, 2, 14), relax = ramp(f, 20, 33);
    cairo_save(c);
    direction::frameShot(c, n);
    d.now.draw(c);
    if (!pose) {
        double a = ramp(f, 2, 4);
        for (int side = 0; side < 2; side++)
            eye(c, d, side, -13 + a * 6, 1 + 11 * a, .46 - a * .33);
    } else {
        cairo_push_group(c);
        cairo_save(c);
        cairo_translate(c, -4 * ramp(f, 11, 33), 4 * relax - 3 * ramp(f, 10, 16));
        poses[pose]->draw(c);
        perform(c, *poses[pose], marks[pose], n);
        if (pose == 3)
            shine(c, 1098, 458, .31 * ramp(f, 10, 19) * ramp(f, 25, 21), .97);
        cairo_restore(c);
        cairo_pop_group_to_source(c);
        auto layer = cairo_pattern_create_linear(328, 0, 482, 0);
        stop(layer, 0, 0xffffff, 0.);
        stop(layer, 1, 0xffffff);
        cairo_mask(c, layer);
        cairo_pattern_destroy(layer);
    }
    // Keep the foreground reverse, wind and particles on a continuous clock.
    wisp(c, 634, -18, 395, 122, 315, 537 + 56 * away, 598, 706 + 48 * away, 21 * wind, 1.84, .81);
    wisp(c, 598, -11, 511, 244, 94, 397, 381, 576, 25 * sin(4.1 * t - .72), 1.56, .88);
    wisp(c, 1415, 268 + 65 * away, 1381, 425, 1159, 748, 1368 - 26 * away, 945, 23 * sin(3.2 * t - .77),
         1.7, .69, 0xfce0df, 0x955660);
    glow(c, 522, 745, 408, .12 + .09 * relax);
    sparkle(c, t + .83, 173, 604, 223, 152, .38);
    dust(c, t + 35, 2, 1.4);
    cairo_restore(c);
}
