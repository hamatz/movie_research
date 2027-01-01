#include "acting.hpp"
#include "sea.hpp"

using namespace studio;
namespace {
using namespace coast;
struct Shot {
    int first, end;
    string pose;
    double x, y, size;
    Camera lens;
    std::unique_ptr<Acting> act;
};

std::vector<Shot> cutList(const std::map<string, Portrait>& cast) {
    std::ifstream input("cuts.tsv");
    std::vector<Shot> shots;
    string line;
    while (std::getline(input, line)) {
        if (line.empty() || line[0] == '#')
            continue;
        std::istringstream r(line);
        int first, end;
        double x, y, size;
        string name, pose, camera;
        if (!(r >> first >> end >> name >> pose >> x >> y >> size >> camera) ||
            first != (shots.empty() ? 0 : shots.back().end) || end <= first || !(size > 0))
            throw std::runtime_error("Invalid cut: " + line);
        auto acting = cast.contains(pose) ? std::make_unique<Acting>(name, pose) : nullptr;
        if (!acting && pose != "duo" && pose != "gust" && pose != "hands" && pose != "ocean")
            throw std::runtime_error("Unknown drawing " + pose);
        shots.push_back(
            {first, end, pose, x, y, size, Camera("acting/" + camera + ".camera"), std::move(acting)});
    }
    if (shots.empty())
        throw std::runtime_error("Empty edit");
    return shots;
}

void stage(C* c, const Cel& actors, const string& pose, double t) {
    Layer l(c);
    cairo_translate(c, -2, -2);
    cairo_scale(c, (W + 6.) / actors.w, (W + 6.) / actors.w);
    actors.paint(c);
    breeze(c, t, pose);
    // Cool foreground shadow falls away as the sea brightens.
    if (t < 3.) {
        rgba(c, 0x101936, .52 * (1 - ramp(t, .04, 2.86)));
        cairo_mask_surface(c, actors.get(), 0, 0);
    }
}

void finish(C* c, double t, bool left) {
    Layer l(c);
    double x = left ? 59 : 1154;
    glow(c, x, 116, 500, .108 + .025 * sin(2 * t));
    cairo_translate(c, W * .50, H * .44);
    cairo_scale(c, 901, 579);
    auto g = cairo_pattern_create_radial(0, 0, .35, 0, 0, 1.22);
    stop(g, 0, 0x1a2449, 0);
    stop(g, .51, 0x121a41, .027);
    stop(g, 1, 0x0b183a, .252);
    cairo_set_source(c, g);
    cairo_paint(c);
    cairo_pattern_destroy(g);
}

void shoot(int start, int end) {
    Art ocean("art/ocean.png"), base("art/duo.png"), wind("art/gust.png"), ren("art/ren.png"),
        reply("art/answer.png"), half("art/soft.png"), lid("art/lid.png"), sight("art/sight.png"),
        look("art/regard.png"), warm("art/warm.png"), rest("art/rest.png"), loose("art/loose.png"),
        touch("art/touch.png"), grasp("art/grasp.png");
    auto cast = readPortraits("heads.tsv", {{"sight", sight.s},
                                            {"ren", ren.s},
                                            {"answer", reply.s},
                                            {"soft", half.s},
                                            {"lid", lid.s},
                                            {"regard", look.s},
                                            {"warm", warm.s},
                                            {"rest", rest.s}});
    Cel duo(base.s, 0, 0, base.w, base.h), gust(wind.s, 0, 0, wind.w, wind.h);
    ExposureSheet hands("grip.tsv", {{"loose", loose.s}, {"touch", touch.s}, {"grasp", grasp.s}});
    auto drops = readTears("acting/tears.tsv");
    Sea sea(ocean);
    auto shots = cutList(cast);
    if (start < 0 || start >= end || end > shots.back().end)
        throw std::runtime_error("Outside sequence");
    Cel screen(W, H);
    for (auto& shot : shots) {
        auto& pose = shot.pose;
        bool left = shot.act && cast.at(pose).actor == 0;
        for (int n = std::max(start, shot.first); n < std::min(end, shot.end); ++n) {
            double t = n / double(rate);
            auto c =
                std::unique_ptr<C, decltype(&cairo_destroy)>(cairo_create(screen.get()), cairo_destroy);
            auto ctx = c.get();
            {
                Layer cameraSpace(ctx);
                shot.lens.at(n - shot.first).apply(ctx);
                if (shot.act || pose == "hands") {
                    sea.background(ctx, t, left, pose == "hands");
                    if (shot.act) {
                        auto& face = cast.at(pose);
                        Layer actor(ctx);
                        Posture{}.place(ctx, shot.x, shot.y, shot.size, face.mx, face.my);
                        shot.act->play(ctx, face, pose, shot.first, n, drops);
                    } else
                        hands.draw(ctx, n);
                } else {
                    sea.vista(ctx, t);
                    if (pose != "ocean")
                        stage(ctx, pose == "duo" ? duo : gust, pose, t);
                }
            }
            finish(ctx, t, left);
            if (cairo_status(ctx) != CAIRO_STATUS_SUCCESS)
                throw std::runtime_error(cairo_status_to_string(cairo_status(ctx)));
            cairo_surface_flush(screen.get());
            if (fwrite(cairo_image_surface_get_data(screen.get()), 1, W * H * 4, stdout) != W * H * 4)
                throw std::runtime_error("Encoder closed");
        }
    }
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 4)
        return 1;
    try {
        readScore(argv[3]);
        shoot(std::stoi(argv[1]), std::stoi(argv[2]));
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 2;
    }
}
