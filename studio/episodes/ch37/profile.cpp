#include "field.hpp"
#include "native/actors/hand.hpp"
#include "cast/ren/forearm.hpp"
#include "lips.hpp"
#include "reach.hpp"
int main(int argc, char** argv) {
    if (argc < 4)
        return 1;
    readScore(argv[3]);
    Script sheet("scores/reach.tsv");
    Art bay("sets/voice_horizon.png"), ren("ren/voice_profile.png"), pair("sets/hands_shore.png"),
        cu("sets/hands_profile.png"), model("ren/hands_model.png");
    if (cairo_image_surface_get_format(ren.s) != CAIRO_FORMAT_ARGB32)
        return 6;
    std::mt19937 gen(37218);
    std::uniform_real_distribution<double> uni(0, 1);
    for (int i = 0; i < 300; i++)
        seeds.push_back({uni(gen), uni(gen), uni(gen), uni(gen), uni(gen), uni(gen)});
    SurfaceHand hand(model.s);
    const bool cel = argc >= 5;
    const auto format = cel ? CAIRO_FORMAT_ARGB32 : CAIRO_FORMAT_RGB24;
    auto screen = cairo_image_surface_create(format, NX, NY);
    auto dst = cairo_image_surface_create(format, W, H);
    // The field is 940.5px on a 941px plate. Its lower half-pixel blends
    // with the preceding drawing. Prime that row on a standalone close-up.
    const int start = atoi(argv[1]);
    int first = (!cel && start == 2172) ? start - 1 : start;
    for (int n = first; n < atoi(argv[2]); n++) {
        Pose p(sheet.at(n), n >= 2172);
        C* c = cairo_create(screen);
        cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
        cairo_set_line_join(c, CAIRO_LINE_JOIN_ROUND);
        if (cel) {
            cairo_set_operator(c, CAIRO_OPERATOR_CLEAR);
            cairo_paint(c);
            cairo_set_operator(c, CAIRO_OPERATOR_OVER);
        } else if (p.close)
            profile(c, cu, p);
        else
            fixedPair(c, ren, bay, pair, p);
        hand.draw(p);
        forearm(c, p);
        if (cel) {
            cairo_set_source_surface(c, hand.film, 0, 0);
            cairo_paint(c);
        } else
            light(c, p, hand);
        if (cairo_status(c))
            return 3;
        cairo_destroy(c);
        cairo_surface_flush(screen);
        if (n < start)
            continue;
        C* d = cairo_create(dst);
        cairo_scale(d, W / F, H / V);
        cairo_set_source_surface(d, screen, 0, 0);
        cairo_pattern_set_filter(cairo_get_source(d), CAIRO_FILTER_BEST);
        cairo_pattern_set_extend(cairo_get_source(d), CAIRO_EXTEND_PAD);
        if (cel)
            cairo_set_operator(d, CAIRO_OPERATOR_SOURCE);
        cairo_paint(d);
        cairo_destroy(d);
        cairo_surface_flush(dst);
        if (cel) {
            auto path = std::string(argv[4]) + "/hand-" + std::to_string(n) + ".png";
            if (std::ifstream(path) || cairo_surface_write_to_png(dst, path.c_str()))
                return 7;
        } else if (fwrite(pixels(dst), 1, W * H * 4, stdout) != W * H * 4)
            return 4;
    }
    cairo_surface_destroy(screen);
    cairo_surface_destroy(dst);
}
