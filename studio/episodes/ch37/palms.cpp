#include "field.hpp"
#include "water.hpp"
#include "cast/ren/whisper.hpp"
// Tiny diagonal pools of refracted sunlight. Constrain them to the portion
// of sea between the two silhouettes above the forearms.
void sunlight(C* c, double t, bool cu) {
    cairo_save(c);
    if (cu) {
        cairo_move_to(c, 624, 211);
        cairo_line_to(c, 1312, 208);
        cairo_line_to(c, 1340, 571);
        cairo_line_to(c, 1056, 561);
        cairo_line_to(c, 840, 492);
        cairo_line_to(c, 748, 341);
    } else {
        cairo_move_to(c, 562, 449);
        cairo_line_to(c, 810, 449);
        cairo_line_to(c, 859, 547);
        cairo_line_to(c, 978, 592);
        cairo_line_to(c, 916, 687);
        cairo_line_to(c, 759, 650);
        cairo_line_to(c, 652, 604);
    }
    cairo_close_path(c);
    cairo_clip(c);
    if (cu)
        sparkle(c, t, 844, 223, 347, 265, .55);
    else
        sparkle(c, t, 644, 461, 170, 150, .42);
    cairo_restore(c);
}
// Eyes, eyelids and mouth are on the original voice clock. Hair and spray
// hold when time stops. The separate layer of rising gold never stops.
void pairShot(C* c, Art& a, const Vowel& k, int n, double z) {
    const bool opening = n < 72;
    const double t = beachTime(n / 24.);
    const double push = opening ? 1.008 + (z - 1.02) * .765 : 1.108 + (z - 1.07852) * 1.135;
    cairo_save(c);
    camera(c, push, opening ? 760 : 852, opening ? 632 : 491);
    a.draw(c);
    sunlight(c, t, false);
    voice(c, a, k, opening);
    // A very small catch light at his lower lash, no change of eyeline.
    double watch = opening ? ramp(n, 22, 29) - ramp(n, 32, 49) : .17;
    shine(c, 665.6, 190.6, .16 + .25 * watch, .46);
    shine(c, 1098, 246, .38 + .24 * cos(4.63 * t - .7), .82);
    // Several loose locks get progressively more wind down to their tips.
    double breeze = sin(3.7 * t - .78) * 9 + cos(5.07 * t + .7) * 3;
    wisp(c, 916, 137, 794, 202, 828, 399, 937, 496, breeze, 1.23, .84, 0xffe2c7, 0x974c42);
    wisp(c, 890, 168, 847, 235, 752, 348, 851, 437, -breeze * .65, 1.28, .77, 0xffe8c2);
    wisp(c, 908, 149, 1014, 14, 1336, 45, 1395, 220, breeze * 1.76, 1.32, .86, 0xffe9cd);
    wisp(c, 1261, 202, 1393, 221, 1500, 317, 1362, 373, -breeze * 1.82, 1.42, .81, 0xffdfbb);
    wisp(c, 962, 469, 969, 507, 987, 581, 937, 567, 9 * cos(3.18 * t), 1.52, .7);
    wisp(c, 309, 151, 289, 183, 263, 186, 268, 214, breeze * .68, 1.16, .64, 0xffab7a, 0x362138);
    glow(c, 733, 427, 122, .096 + .029 * cos(3.15 * t));
    cairo_restore(c);
}
void detailShot(C* c, Art& a, int n, double z) {
    double t = n / 24.;
    cairo_save(c);
    camera(c, z, 605, 435);
    a.draw(c);
    sunlight(c, t, true);
    glow(c, 987, 155, 238, .126 + .037 * cos(2.6 * t));
    // Both wrists stay planted. The light crosses the knuckles in order
    // and departs from the skin. Nothing crosses the notch at the wrists.
    for (int i = 0; i < 3; i++) {
        double x[] = {564, 523, 490}, y[] = {354, 388, 465};
        double u = ramp(n, 77 + i * 8, 109 + i * 8);
        double v = sin(u * 3.14159265);
        glow(c, x[i] + 16, y[i] + 4, 83, .126 * v);
        shine(c, x[i] + 19 * u + 24 * u * u, y[i] - 145 * u * u, .58 * v, .87);
    }
    double b = 10.2 * sin(4.9 * t) + 4.1 * cos(3.83 * t);
    wisp(c, 1548, -60, 1522, 84, 1537, 203, 1403, 284, b * 1.15, 1.93, .76);
    wisp(c, 1565, -49, 1454, 110, 1488, 243, 1678, 332, b * 1.54, 1.95, .68);
    cairo_restore(c);
}
int main(int argc, char** argv) {
    if (argc != 4)
        return 1;
    int first = atoi(argv[1]), last = atoi(argv[2]);
    Cues cues(argv[3]);
    Art pair("sets/palms_first.png"), touch("sets/palms_touch.png");
    if (pair.w != 1672 || pair.h != 941 || touch.w != 1672 || touch.h != 941)
        return 2;
    std::mt19937 gen(3711);
    std::uniform_real_distribution<double> un(0, 1);
    for (int i = 0; i < 490; i++)
        seeds.push_back({un(gen), un(gen), un(gen), un(gen), un(gen), un(gen)});
    S* src = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 1672, 941);
    S* dst = cairo_image_surface_create(CAIRO_FORMAT_RGB24, W, H);
    int count = 0, n, shot;
    double progress, mouth, flare, blink, t, z, ax, ay;
    std::ifstream table("scores/timeline.tsv");
    while (table >> n >> shot >> progress >> mouth >> flare >> blink >> t >> z >> ax >> ay) {
        if (n < first || n >= last)
            continue;
        if (!(n < 128 || (n >= 741 && n < 846)) || shot != int(n >= 72 && n < 128))
            return 3;
        C* c = cairo_create(src);
        cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
        cairo_set_line_join(c, CAIRO_LINE_JOIN_ROUND);
        if (shot)
            detailShot(c, touch, n, z);
        else
            pairShot(c, pair, cues.at(n), n, z);
        if (cairo_status(c))
            return 4;
        cairo_destroy(c);
        cairo_surface_flush(src);
        C* d = cairo_create(dst);
        cairo_save(d);
        cairo_scale(d, W / F, H / V);
        cairo_set_source_surface(d, src, 0, 0);
        cairo_pattern_set_filter(cairo_get_source(d), CAIRO_FILTER_BEST);
        cairo_pattern_set_extend(cairo_get_source(d), CAIRO_EXTEND_PAD);
        cairo_set_operator(d, CAIRO_OPERATOR_SOURCE);
        cairo_paint(d);
        cairo_restore(d);
        timeLock(d, dst, t);
        embers(d, shot, t);
        if (flare > 0) {
            rgba(d, 0xfff5de, flare);
            cairo_paint(d);
        }
        if (cairo_status(d))
            return 5;
        cairo_destroy(d);
        cairo_surface_flush(dst);
        if (fwrite(cairo_image_surface_get_data(dst), 1, W * H * 4, stdout) != W * H * 4)
            return 6;
        count++;
    }
    cairo_surface_destroy(src);
    cairo_surface_destroy(dst);
    return count == last - first ? 0 : 8;
}
