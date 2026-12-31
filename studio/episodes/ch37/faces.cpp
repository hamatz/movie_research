#include "field.hpp"
#include "water.hpp"
#include "performance.hpp"
#include "blocking.hpp"
#include "cast/ren/speech.hpp"
#include "portraits.hpp"
#include "apology.hpp"
#include "dialogue.hpp"
void seed(int val, int count) {
    std::mt19937 gen(val);
    std::uniform_real_distribution<double> un(0, 1);
    seeds.clear();
    for (int i = 0; i < count; i++)
        seeds.push_back({un(gen), un(gen), un(gen), un(gen), un(gen), un(gen)});
}
int main(int argc, char** argv) {
    if (argc != 4)
        return 1;
    int start = atoi(argv[1]), end = atoi(argv[2]);
    sheet.read("scores/breath.tsv", "scores/phrases.tsv");
    readScore(argv[3]);
    Board boy("ren/ren_name"), girl("aoi/aoi_echo");
    Art east("sets/dialogue_east.png"), west("sets/test32_shore.png");
    Plan plan("scores/blocking.tsv");
    Art fist("ren/ren_grip.png", 2, 3);
    Desk faces;
    seed(start < 1045 ? 370035 : 370036, 160);
    auto screen = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 1672, 941);
    auto out = cairo_image_surface_create(CAIRO_FORMAT_RGB24, W, H);
    for (int n = start; n < end; n++) {
        bool sorry = n >= 2252 && n < 2286;
        C* c = cairo_create(sorry ? screen : out);
        cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
        if (n < 1045) {
            cairo_scale(c, W / F, W / F);
            if (n < 873)
                raise(c, faces, n - 840);
            else if (n < 894)
                inhale(c, faces, n - 840);
            else if (n >= 910)
                contact(c, faces, n - 840);
            else
                memory(c, faces, n - 840);
        } else if (sorry) {
            cairo_set_line_join(c, CAIRO_LINE_JOIN_ROUND);
            apology(c, faces, n);
            cairo_destroy(c);
            cairo_surface_flush(screen);
            c = cairo_create(out);
            cairo_save(c);
            cairo_scale(c, W / F, H / V);
            cairo_set_source_surface(c, screen, 0, 0);
            cairo_pattern_set_filter(cairo_get_source(c), CAIRO_FILTER_BEST);
            cairo_pattern_set_extend(cairo_get_source(c), CAIRO_EXTEND_PAD);
            cairo_set_operator(c, CAIRO_OPERATOR_SOURCE);
            cairo_paint(c);
            cairo_restore(c);
        } else {
            auto b = plan.at(n);
            if (b.board == "echo")
                reverse(c, b, girl, east, n, 0);
            else if (b.board == "name")
                reverse(c, b, boy, west, n, 0);
            else if (b.board == "look" || b.board == "agree")
                closeup(c, faces, b, n, 0);
            else if (b.board == "grip")
                clench(c, fist, b, n);
            else
                return 7;
            if (plan.flash[n] > .0001) {
                rgba(c, 0xfff5de, plan.flash[n]);
                cairo_paint(c);
            }
        }
        if (cairo_status(c))
            return 6;
        cairo_destroy(c);
        cairo_surface_flush(out);
        if (fwrite(cairo_image_surface_get_data(out), 1, W * H * 4, stdout) != W * H * 4)
            return 8;
    }
    cairo_surface_destroy(out);
    cairo_surface_destroy(screen);
}
