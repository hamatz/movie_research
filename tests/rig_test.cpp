// This test uses a blank surface and synthetic cues only.
#include "native/actors/gesture.hpp"
#include "native/actors/hand.hpp"
#include "native/actors/look.hpp"
#include "native/actors/neck.hpp"
#include "native/actors/posture.hpp"
#include "native/actors/speech.hpp"
#include "native/actors/tears.hpp"
#include "native/camera/lens.hpp"
#include "native/core/cel.hpp"
#include <cassert>

static bool near(double a, double b) {
    return std::abs(a - b) < 1e-9;
}

template <typename Func> void mustReject(Func operation) {
    bool raised = false;
    try {
        operation();
    } catch (const std::runtime_error&) {
        raised = true;
    }
    assert(raised);
}

int main() {
    // A tear stays pinned at the lash until it spills. Only the lower
    // part of the registered path follows the jaw. Detachment is a
    // ballistic event in an upright reference frame, including when
    // rendering a short extract starting after release.
    {
        using namespace studio::tears;
        studio::tears::Cue q{2, 6, 16, 20, 2.};
        q.validate();
        mustReject([] { studio::tears::Cue{0, 1, 1, 3, 1}.validate(); });
        mustReject([] { studio::tears::Cue{0, 1, 2, 3, 0}.validate(); });
        assert(near(q.progress(4), 0.) && near(q.progress(16), 1.));
        for (int n = q.spill; n < q.chin; ++n)
            assert(q.progress(n) < q.progress(n + 1));
        Path path{{Point{12, 4}, {12, 7}, {11, 10}, {11, 12}, {11, 15}, {12, 20}, {12, 22}}};
        auto lash = path.at(0, {2, 5});
        auto chin = path.at(1, {2, 5});
        assert(near(lash.x, 12) && near(lash.y, 4));
        assert(near(chin.x, 14) && near(chin.y, 27));
        auto a = airborne(chin, .04, 3000, 12);
        auto b = airborne(chin, .08, 3000, 12);
        assert(near(b.x - chin.x, 2 * (a.x - chin.x)));
        assert(near(b.y - chin.y, 4 * (a.y - chin.y)));
        studio::Cel surface(64, 64);
        auto c = cairo_create(surface.get());
        int origin = -1;
        auto jaw = [](int) { return Point{1, 2}; };
        auto place = [&](int n) {
            origin = n;
            cairo_translate(c, 2, 3);
            cairo_rotate(c, n * .001);
        };
        draw(c, path, q, q.release + 1, jaw, place, 3000, 12);
        assert(origin == q.release);
        double x = 0, y = 0;
        cairo_user_to_device(c, &x, &y);
        assert(near(x, 0) && near(y, 0));
        assert(cairo_status(c) == CAIRO_STATUS_SUCCESS);
        cairo_destroy(c);
    }
    // A raised hand can be fixed higher than the collar. A detail on the
    // skull and the lip drawing must follow the same pivot and scale.
    {
        std::ofstream("neck.tsv") << "12.5 14.5\n0 1 4\n6 1 4\n10 12 18\n";
        studio::Neck neck("neck.tsv");
        assert(near(neck.at(4).weight(6), 0));
        assert(near(neck.at(12).weight(6), 1));
        assert(near(neck.at(12).weight(15), .5));
        std::ofstream("bad-neck.tsv") << "2 1\n0 4 3\n";
        mustReject([] { studio::Neck("bad-neck.tsv").at(0); });
        studio::Cel drawing(25, 25);
        auto ink = cairo_create(drawing.get());
        for (auto [x, y] : {std::pair{3, 7}, {12, 4}, {16, 20}}) {
            cairo_rectangle(ink, x, y, 1, 1);
            cairo_set_source_rgb(ink, 1, 1, 1);
            cairo_fill(ink);
        }
        cairo_destroy(ink);
        for (double degrees : {-6., 0., 6.}) {
            studio::Cel result(25, 25);
            auto ctx = cairo_create(result.get());
            studio::HeadTilt tilt(neck, degrees);
            tilt.paint(ctx, drawing);
            tilt.place(ctx);
            double x = 12.5, y = 4.5;
            cairo_user_to_device(ctx, &x, &y);
            cairo_destroy(ctx);
            cairo_surface_flush(result.get());
            auto p = reinterpret_cast<uint32_t*>(cairo_image_surface_get_data(result.get()));
            assert(p[7 * 25 + 3] == 0xffffffffU);
            assert(p[20 * 25 + 16] == 0xffffffffU);
            assert((p[int(y) * 25 + int(x)] >> 24) > 192);
            assert(int(x) == (degrees == 0 ? 12 : degrees < 0 ? 11 : 13));
        }
    }
    // The pivot moves across the sheet. Its projection on the floor must
    // stay at (5,6) even if the drawings have different margins.
    {
        studio::Cel paper(16, 8), screen(12, 12);
        auto paint = cairo_create(paper.get());
        for (int x : {1, 13}) {
            cairo_set_source_rgb(paint, x == 1, 0, x == 13);
            cairo_rectangle(paint, x, 4, 1, 1);
            cairo_fill(paint);
        }
        cairo_destroy(paint);
        std::ofstream("steps.tsv") << "0 sheet 0 0 8 8 1 4 5 6 1\n"
                                   << "3 sheet 8 0 8 8 13 4 5 6 1\n";
        studio::ExposureSheet steps("steps.tsv", {{"sheet", paper.get()}});
        for (int n : {0, 2, 3, 9}) {
            auto ctx = cairo_create(screen.get());
            cairo_set_operator(ctx, CAIRO_OPERATOR_SOURCE);
            steps.draw(ctx, n);
            cairo_destroy(ctx);
            cairo_surface_flush(screen.get());
            auto p = reinterpret_cast<uint32_t*>(cairo_image_surface_get_data(screen.get()));
            for (int k = 0; k < 144; ++k)
                assert(p[k] == (k == 77 ? (n < 3 ? 0xffff0000U : 0xff0000ffU) : 0U));
        }
        std::ofstream("bad-pivot.tsv") << "0 sheet 0 0 8 8 13 4 5 6 1\n";
        mustReject([&] { studio::ExposureSheet bad("bad-pivot.tsv", {{"sheet", paper.get()}}); });
    }
    // Relative time, subframe lag between the two eyes and holds outside the keys.
    std::ofstream("look.tsv") << "# synthetic\n0 0 0 0 0 1\n10 2 4 1 2 .5\n";
    studio::EyeAction look("look.tsv");
    assert(look.at(-.145).lid == 0 && look.at(99).lid == 1);
    assert(near(look.at(5).lid, .5) && near(look.at(5).x, 1));
    assert(look.at(5 - .145).lid < look.at(5).lid);
    assert(look.reaction(5).weight == 0);
    // A single take can have differently spaced eye and silent jaw keys.
    std::ofstream("answer.tsv") << "0 0 0 0 0 1\n10 2 4 1 2 .5\n[face]\n"
                                << "# smile part jaw cheek weight\n"
                                << "0 0 0 0 0 0\n4 1 .5 .25 .8 1\n6 0 0 .7 0 1\n";
    studio::EyeAction reply("answer.tsv");
    assert(near(reply.at(5).lid, .5));
    assert(near(reply.reaction(2).smile, .5));
    assert(near(reply.reaction(6).part, 0) && near(reply.reaction(6).jaw, .7));
    assert(near(reply.reaction(4).cheek, .8));
    for (const auto* line : {"[unknown]\n", "[face]\n", "[face]\n0 1.1 0 0 0 1\n"}) {
        std::ofstream("invalid.tsv") << "0 0 0 0 0 1\n" << line;
        mustReject([] { studio::EyeAction("invalid.tsv").reaction(0); });
    }
    std::ofstream("beats.tsv") << "0 0 -1 3 0\n0 4 8 2 0\n2 4 -1 0 1\n";
    studio::Gesture<2> gesture("beats.tsv");
    assert(near(gesture.sample(2)[0], 4) && near(gesture.sample(3)[1], .5));
    assert(near(gesture.sample(4)[0], 5) && near(gesture.sample(8)[0], 3));
    assert(near(gesture.sample(9)[1], 1));

    // The camera acts around its pivot. A subsequent actor transform must
    // not leak to the camera or the next layer, even after an exception.
    std::ofstream("lens.tsv") << "0 1 5 6\n8 2 5 6\n";
    studio::Camera camera("lens.tsv");
    auto* surface = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 40, 40);
    auto* c = cairo_create(surface);
    camera.at(4).apply(c);
    auto position = [&](double x, double y) {
        cairo_user_to_device(c, &x, &y);
        return std::pair{x, y};
    };
    assert(position(5, 6) == std::make_pair(5., 6.));
    const auto background = position(7, 8);
    assert(background == std::make_pair(8., 9.));
    mustReject([&] {
        studio::Layer performer(c);
        cairo_translate(c, 10, 11);
        assert(position(7, 8) != background);
        throw std::runtime_error("retake");
    });
    assert(position(7, 8) == background);
    mustReject([&] { studio::Lens{0, 0, 0}.apply(c); });
    // Rotation and scale must preserve the attachment point regardless of
    // the shoulder lag. Local time can differ from the mouth's exposure.
    std::ofstream("actor.tsv") << "0 6 -1 8 4 .06 -3 0 0 .5\n4 8 12 0 0 0 0 -4 1 0\n";
    studio::UpperBody action("actor.tsv");
    assert(near(action.at(3).shoulderX, 0) && near(action.at(6).shoulderX, -2));
    assert(near(action.at(20).effort, .5));
    {
        studio::Layer actor(c);
        auto body = action.at(6);
        body.place(c, 5, 6, 2, 100, 90);
        auto [x, y] = position(100, 90);
        assert(near(x, 17) && near(y, 12));
    }
    assert(position(7, 8) == background);
    for (const auto* cue : {"0 0 -1 0 0 -1 0 0 0 0\n", "0 0 -1 0 0 0 0 0 0 1.1\n"}) {
        std::ofstream("invalid.tsv") << cue;
        mustReject([] { studio::UpperBody("invalid.tsv").at(0); });
    }
    // Registration follows the head before a jaw or lip transform.
    std::ofstream("teeth.tsv") << "0 2 1 .4 33 -.02 0\n";
    setenv("STUDIO_TEETH", "teeth.tsv", 1);
    arch::Maxilla held(c, 17, 1);
    assert(held.n == 17 && held.k.first == 0);
    arch::Maxilla teeth(c, 0);
    cairo_translate(c, 2, 5);
    assert(near(teeth.head.xx, 1.5) && near(teeth.head.x0, -2.5));
    assert(teeth.bow(1, 0, 0) == 0 && teeth.bow(1, .3, 0) > teeth.bow(1, .3, 1));
    cairo_destroy(c);
    cairo_surface_destroy(surface);

    // No absolute episode frames required by the shared hand rig.
    std::ofstream("hand.tsv") << "0 2 1 0 0 0 0 0 0 0 0\n4 6 1 0 0 0 1 1 1 1 1\n";
    Script hand("hand.tsv");
    Pose far(hand.at(2)), close(hand.at(2), true);
    assert(near(far.k.v[5], .5) && !far.close && close.close);

    for (auto* data : {"", "1 2\n", "0 4\n0 8\n", "0 nan\n"}) {
        std::ofstream("bad.tsv") << data;
        mustReject([] { studio::Track<1> track("bad.tsv"); });
    }
    std::ofstream("bad.tsv") << "0 4 3 1\n";
    mustReject([] { studio::Gesture<1> movement("bad.tsv"); });
    std::ofstream("bad.tsv") << "0 0 1 1.1 0 .8\n";
    mustReject([] { studio::EyeAction("bad.tsv").at(0); });
}
