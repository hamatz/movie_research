#include "field.hpp"
#include "water.hpp"
#include "performance.hpp"
#include "shout.hpp"
#include "swash.hpp"
int main(int argc, char** argv) {
    if (argc != 4)
        return 1;
    int a = atoi(argv[1]), b = atoi(argv[2]);
    sheet.read(argv[3], "scores/phrases.tsv");
    Art ren("ren/tide_ren.png"), bay("sets/tide_bay.png"), shore("sets/tide_shore.png"),
        beads("sets/tide_beads.png");
    for (auto image : {&ren, &bay, &shore, &beads})
        if (image->w != 1672 || image->h != 941)
            return 2;
    if (cairo_image_surface_get_format(ren.s) != CAIRO_FORMAT_ARGB32)
        return 3;
    Foreground foreground(bay);
    std::mt19937 gen(3711);
    std::uniform_real_distribution<double> un(0, 1);
    for (int i = 0; i < 490; i++)
        seeds.push_back({un(gen), un(gen), un(gen), un(gen), un(gen), un(gen)});
    S* src = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 1672, 941);
    S* dst = cairo_image_surface_create(CAIRO_FORMAT_RGB24, W, H);
    for (int n = a; n < b; n++) {
        C* c = cairo_create(src);
        cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
        cairo_set_line_join(c, CAIRO_LINE_JOIN_ROUND);
        bool wide = (n >= 250 && n < 324) || (n >= 514 && n < 644);
        if (n >= 218 && n < 250)
            shout(c, ren, bay, foreground, n);
        else if (wide)
            seaside(c, shore, n);
        else if (n >= 367 && n < 441)
            insert(c, beads, n);
        else
            return 4;
        if (cairo_status(c))
            return 5;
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
        timeLock(d, dst, n / 24.);
        if (n < 250)
            embers(d, 3, n / 24.);
        if (wide) {
            cairo_save(d);
            camera(d, framing(n), 809 * W / F, 550 * H / V);
            cairo_translate(d, -94, 34);
            embers(d, 4, n / 24.);
            cairo_restore(d);
        }
        if (cairo_status(d))
            return 6;
        cairo_destroy(d);
        cairo_surface_flush(dst);
        if (fwrite(cairo_image_surface_get_data(dst), 1, W * H * 4, stdout) != W * H * 4)
            return 7;
    }
    cairo_surface_destroy(src);
    cairo_surface_destroy(dst);
}
