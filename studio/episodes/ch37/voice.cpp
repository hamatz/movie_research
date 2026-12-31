#include "field.hpp"
#include "water.hpp"
#include "performance.hpp"
#include "blocking.hpp"
#include "cast/ren/speech.hpp"
#include "sea.hpp"
#include "plea.hpp"
// Native transparent mouth cels for checking the same brush work without
// the head. Rotate into the coordinate system of the relevant pose.
int exportMouth(const char* dest, const Line& line) {
    for (const Vowel& pose : line.keys) {
        S* frame = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 640, 360);
        C* c = cairo_create(frame);
        cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
        cairo_set_line_join(c, CAIRO_LINE_JOIN_ROUND);
        cairo_translate(c, 320, 139);
        cairo_scale(c, 146, 146);
        voice(c, pose);
        cairo_destroy(c);
        string path = string(dest) + "/lip-" + std::to_string(pose.n) + ".png";
        if (std::ifstream(path) || cairo_surface_write_to_png(frame, path.c_str()))
            return 21;
        cairo_surface_destroy(frame);
    }
    return 0;
}
int main(int argc, char** argv) {
    if (argc != 4)
        return 1;
    int a = atoi(argv[1]), b = atoi(argv[2]);
    sheet.read("scores/breath.tsv", "scores/phrases.tsv");
    Line line(argv[3]);
    if (a == -2)
        return exportMouth(argv[2], line);
    Art ren("ren/voice_plea.png"), sky("sets/voice_evening.png"), back("sets/test32_shore.png");
    Board boy("ren/ren_plead");
    Plan plan("scores/blocking.tsv");
    if (cairo_image_surface_get_format(ren.s) != CAIRO_FORMAT_ARGB32)
        return 3;
    std::mt19937 gen(370036);
    std::uniform_real_distribution<double> un(0, 1);
    for (int i = 0; i < 160; i++)
        seeds.push_back({un(gen), un(gen), un(gen), un(gen), un(gen), un(gen)});
    S* src = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 1672, 941);
    S* dst = cairo_image_surface_create(CAIRO_FORMAT_RGB24, W, H);
    for (int n = a; n < b; n++) {
        C* c = cairo_create(src);
        cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
        cairo_set_line_join(c, CAIRO_LINE_JOIN_ROUND);
        if (n >= 1812 && n < 1854)
            remember(c, back, boy, plan, line.keys.at(n - line.keys.front().n));
        else if (n >= 2208 && n < 2252)
            pleaShot(c, ren, sky, n);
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
