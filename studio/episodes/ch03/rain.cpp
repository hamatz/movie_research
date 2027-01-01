#include "native/actors/portrait.hpp"
#include <random>
#include <memory>
#include <optional>

using namespace studio;

namespace {
struct Shot {
    int first, last;
    string name, pose;
    double x, y, size, bx, by, zoom;
    Camera lens;
    std::unique_ptr<UpperBody> body;
    std::unique_ptr<EyeAction> action;
    std::unique_ptr<Neck> neck;
    std::unique_ptr<Track<1>> tilt;
};
std::vector<Shot> readEdit(bool fixed) {
    std::vector<Shot> edit;
    std::ifstream input(fixed ? "acting/steady/cuts.tsv" : "cuts.tsv");
    std::string row;
    while (std::getline(input, row)) {
        if (row.empty() || row[0] == '#')
            continue;
        int first, last;
        string name, pose, lens;
        double x, y, size, bx, by, zoom;
        std::istringstream r(row);
        if (!(r >> first >> last >> name >> pose >> x >> y >> size >> bx >> by >> zoom >> lens) ||
            first >= last || (!edit.empty() && edit.back().last != first))
            throw std::runtime_error("Invalid cut: " + row);
        bool wide = pose == "stage";
        bool lock = fixed && !wide;
        string path = "acting/" + name;
        edit.push_back({first, last, name, pose, x, y, size, bx, by, zoom,
                        Camera("acting/" + lens + ".camera"),
                        wide || lock ? nullptr : std::make_unique<UpperBody>(path + ".body"),
                        wide ? nullptr : std::make_unique<EyeAction>(path + ".eyes"),
                        lock ? std::make_unique<Neck>("acting/neck/" + pose + ".tsv") : nullptr,
                        lock ? std::make_unique<Track<1>>("acting/steady/" + name + ".tilt") : nullptr});
    }
    if (edit.empty())
        throw std::runtime_error("Empty cut list");
    return edit;
}

// All rain lives beyond the dry lip of the bridge. The background and
// foreground performers have their own transforms and clocks.
void downpour(C* c, double t, bool wide) {
    Layer layer(c);
    cairo_rectangle(c, 0, 0, W, 558);
    cairo_clip(c);
    cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
    for (const auto& p : seeds) {
        double age = wrap(t * (1. + p.b * 1.28) + p.a, 1.);
        double y = -60 + age * 670, x = wrap(W * p.c - 39 * age + 6 * sin(.92 * t + 6 * p.d), W);
        if (wide && (x < 205 || y < 132 - .155 * x))
            continue;
        double k = .4 + p.d * .6;
        double length = (wide ? 9 : 13) * k * (.89 + p.e);
        double a = (wide ? .26 : .125) * (.32 + p.f * .68);
        cairo_move_to(c, x, y);
        cairo_rel_line_to(c, -length * .067, length);
        stroke(c, (x > 923 && x < 1028) ? 0xffdaac : 0xb8d8ff, (wide ? .98 : 1.6) * k, a);
        if (wide && p.b > .61 && p.f < .55) {
            double r = wrap(t * (2.4 + p.b) + p.a, 1);
            ellipse(c, 228 + 1034 * p.a, 466 + 86 * p.d, 1 + 4 * r, .6, 0xd8ecff, (1 - r) * .59);
            if (r < .3)
                ellipse(c, 228 + 1034 * p.a, 466 + 86 * p.d - 4 * sin(r * 10), .7, 1., 0xc5dcfc, .58);
        }
    }
    glow(c, 995, 119, 120, .095 + .015 * sin(1.6 * t));
}
void background(C* c, const Shot& shot, const Cel& plate, double t, bool wide) {
    Layer layer(c);
    if (!wide) {
        cairo_translate(c, W * .5, H * .5);
        cairo_scale(c, shot.zoom, shot.zoom);
        cairo_translate(c, -shot.bx, -shot.by);
    }
    plate.paint(c, -1, -1, (W + 3.) / plate.w);
    downpour(c, t, wide);
}
void border(C* c) {
    Layer layer(c);
    cairo_translate(c, W * .50, H * .44);
    cairo_scale(c, 840, 570);
    auto g = cairo_pattern_create_radial(0, 0, .27, 0, 0, 1.16);
    stop(g, 0, 0x091431, 0);
    stop(g, .51, 0x0b1231, .04);
    stop(g, 1, 0x020920, .42);
    cairo_set_source(c, g);
    cairo_paint(c);
    cairo_pattern_destroy(g);
}
void company(C* c, const Cel& ren, const ExposureSheet& motion, int frame, double t) {
    soft(c, 294, 647, 260, 43, 0x080f25, .86);
    soft(c, 274, 638, 149, 22, 0x080916, .91);
    double seated = 1 - ramp(frame, 248, 262);
    soft(c, 788, 617, 135 + 95 * seated, 24, 0x050818, .81);
    soft(c, 784, 614, 68 + 54 * seated, 10, 0x000312, .94);
    soft(c, 784, 611, 168, 9, 0xffb660, .063);
    // Ren sits a little closer to us. His supporting palm stays on the ground.
    {
        Layer l(c);
        double lift = ramp(frame, 246, 278);
        cairo_translate(c, 279, 644);
        cairo_rotate(c, -.022 * lift + .0022 * sin(t * 2.8));
        cairo_scale(c, 1, 1 + .018 * lift + .006 * sin(t * 2.7));
        ren.anchor(c, 0, 0, .574, 303, 606);
    }
    motion.draw(c, frame);
    for (auto p : seeds) {
        if (p.e > .17)
            continue;
        double k = wrap(p.a + t * (.84 + p.b), 1.);
        double x = 982 + (p.d - .5) * 168, y = 540 + 38 * p.c;
        ellipse(c, x, y, 2 + 6 * k, .48, 0xffcf7b, .28 * sin(k * 3.14159265));
    }
}

void shoot(int begin, int end, bool fixed) {
    Art half("art/half.png"), shut("art/shut.png");
    Art city("art/world.png"), faces("art/faces.png"), companyArt("art/company.png"),
        reactions("art/reactions.png"), rise("art/rise.png"), turn("art/turn.png"), bow("art/bow.png");
    std::map<string, S*> sheets = {
        {"half", half.s},           {"shut", shut.s}, {"faces", faces.s}, {"company", companyArt.s},
        {"reactions", reactions.s}, {"rise", rise.s}, {"turn", turn.s},   {"bow", bow.s}};
    Cel world(city.s, 0, 0, city.w, city.h), softWorld = world.defocus(8);
    Cel ren(companyArt.s, 0, 0, 617, 620);
    std::optional<Art> squint, smile;
    if (fixed) {
        squint.emplace("art/squint.png");
        smile.emplace("art/smile.png");
        sheets.emplace("squint", squint->s);
        sheets.emplace("smile", smile->s);
    }
    auto cast = readPortraits(fixed ? "acting/steady/heads.tsv" : "heads.tsv", sheets);
    ExposureSheet motion("dance.tsv", sheets);
    auto edit = readEdit(fixed);
    std::mt19937 gen(301);
    std::uniform_real_distribution<double> uniform(0, 1);
    for (int i = 0; i < 1190; i++)
        seeds.push_back(
            {uniform(gen), uniform(gen), uniform(gen), uniform(gen), uniform(gen), uniform(gen)});
    Cel screen(W, H);
    int count = 0;
    for (const auto& shot : edit)
        for (int frame = std::max(begin, shot.first); frame < std::min(shot.last, end); frame++) {
            int f = frame - shot.first;
            double t = frame / double(rate);
            bool wide = shot.pose == "stage";
            auto c = cairo_create(screen.get());
            rgba(c, 0x091427);
            cairo_paint(c);
            {
                Layer cameraSpace(c);
                shot.lens.at(f).apply(c);
                background(c, shot, wide ? world : softWorld, t, wide);
                if (wide)
                    company(c, ren, motion, frame, t);
                else {
                    const auto& face = cast.at(shot.pose);
                    auto body = shot.body ? shot.body->at(f) : Posture{};
                    auto eyes = shot.action->at(f);
                    auto reaction = shot.action->reaction(f);
                    Layer actor(c);
                    body.place(c, shot.x, shot.y, shot.size, face.mx, face.my);
                    std::optional<HeadTilt> head;
                    if (shot.neck)
                        head.emplace(*shot.neck, shot.tilt->sample(f)[0]);
                    face.perform(c, body, eyes, reaction, lines.at(frame), head ? &*head : nullptr);
                }
            }
            border(c);
            if (cairo_status(c) != CAIRO_STATUS_SUCCESS)
                throw std::runtime_error("Failed to draw");
            cairo_destroy(c);
            cairo_surface_flush(screen.get());
            if (fwrite(cairo_image_surface_get_data(screen.get()), 1, W * H * 4, stdout) != W * H * 4)
                throw std::runtime_error("Encoder closed");
            count++;
        }
    if (count != end - begin)
        throw std::runtime_error("Incomplete edit");
}
} // namespace
int main(int argc, char** argv) {
    if (argc != 4 && (argc != 5 || string(argv[4]) != "steady"))
        return 1;
    try {
        readScore(argv[3]);
        shoot(std::stoi(argv[1]), std::stoi(argv[2]), argc == 5);
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 2;
    }
    return 0;
}
