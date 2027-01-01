#pragma once
#include "native/actors/hand.hpp"

namespace ren {
// Dorsal view of the same right hand against the chest. While the fist is
// closed the fingers are occluded. Keep the painted thumb and all four
// knuckles from the clenched cel in front of the unfolding phalanges.
inline void fingers(C* c, const Cue& pose, bool finish) {
    const Pt knuckles[] = {{226, 339}, {235, 355}, {236, 372}, {232, 387}};
    const double bearing[] = {-.81, -.55, -.38, -.22};
    for (int i = 3; i >= 0; --i) {
        const auto& digit = anatomy[i];
        Pt bones[] = {digit.root, digit.pip, digit.dip, digit.tip};
        double bend = pose.v[i + 5], yaw = bearing[i], radius = digit.r * .098;
        double curl[] = {1.55 * bend, 1.28 * bend + .12, .82 * bend + .07};
        double side[] = {0, .52, .48};
        Pt p[4] = {knuckles[i]};
        double angle = 0;
        for (int j = 0; j < 3; ++j) {
            angle += curl[j];
            yaw += side[j] + .12 * bend;
            // Project only the near segment of a folded finger. The rest
            // of it runs behind the knuckle, toward the shirt.
            double length = (bones[j + 1] - bones[j]).len() * .084;
            Pt axis = unit(yaw + TAU / 4);
            Pt delta = unit(yaw).roll(axis, min(angle, TAU / 4)) * length;
            p[j + 1] = p[j] + delta;
        }
        Pt end = p[3];
        if (end.x < p[0].x + 2)
            continue;
        studio::Layer finger(c);
        double opening = ramp((end - p[0]).x, 6., 23.);
        if (finish && opening < .001)
            continue;
        if (finish)
            cairo_push_group(c);
        double taper[] = {1.08, .90, .79, .70};
        auto strokeBones = [&](double offset, double extra, int ink, double alpha) {
            cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
            for (int j = 0; j < 3; ++j) {
                double a = radius * taper[j] + extra, b = radius * taper[j + 1] + extra;
                Pt q = p[j], r = p[j + 1];
                Pt normal = Pt{q.y - r.y, r.x - q.x}.norm();
                q.y += offset;
                r.y += offset;
                move(c, q + normal * a);
                line(c, r + normal * b);
                line(c, r - normal * b);
                line(c, q - normal * a);
                cairo_close_path(c);
                rgba(c, ink, alpha);
                cairo_fill(c);
                ellipse(c, q.x, q.y, a, a, ink, alpha);
                ellipse(c, r.x, r.y, b, b, ink, alpha);
            }
        };
        strokeBones(.5, .88, 0x603c3e, .97);
        strokeBones(0, 0, 0xc88770, 1.);
        strokeBones(-.55, -.1, 0xffd396, .96);
        strokeBones(.31, -.65, 0xcc917a, 1.);
        strokeBones(-.39, -1.46, 0xda9f87, 1.);
        strokeBones(-1., -2.62, 0xe2a88a, .42);
        for (int j = 1; j < 3; ++j) {
            if (p[j].x - p[j - 1].x > 6) {
                move(c, p[j] + Pt{-1, 2});
                line(c, p[j] + Pt{1, 4});
                stroke(c, 0x925144, .62, .48);
            }
        }
        if (end.x - p[2].x > 3) {
            ellipse(c, end.x - 1.7, end.y - 1.4, 4.1, 2.37, 0xbd796c, .76, .38);
            ellipse(c, end.x - 1.3, end.y - 1.7, 3.9, 2.18, 0xeeb49d, 1., .38);
            ellipse(c, end.x - 1., end.y - 2.5, 2.6, .58, 0xffe6c1, .92, .38);
        }
        if (finish) {
            cairo_pop_group_to_source(c);
            Pt tangent = Pt{end.x - p[0].x, end.y - p[0].y}.norm();
            Pt start = p[0] + tangent * 1.8, high = p[0] + tangent * 9;
            auto mask = cairo_pattern_create_linear(start.x, start.y, high.x, high.y);
            cairo_pattern_add_color_stop_rgba(mask, 0, 0, 0, 0, 0);
            cairo_pattern_add_color_stop_rgba(mask, 1, 0, 0, 0, opening);
            cairo_mask(c, mask);
            cairo_pattern_destroy(mask);
        }
    }
}

inline void release(C* c, S* board, int frame, const studio::Posture& body) {
    static const Script wristKeys("ren/release.tsv");
    auto cue = wristKeys.at(frame);
    auto& a = cue.v;
    double grip = a[9];
    double x = a[0] + body.shoulderX, y = a[1] + body.shoulderY;
    if (y > 493)
        return;
    studio::Layer local(c);
    if (grip > 0) {
        // The folds lose contrast just before the fingertips leave the shirt.
        double u = 226 + body.shoulderX, v = 357 + body.shoulderY;
        auto fold = [&](double dx, double dy) {
            cairo_move_to(c, u, v);
            cairo_rel_curve_to(c, .28 * dx, .23 * dy + 4, .7 * dx, .9 * dy, dx, dy);
            cairo_rel_curve_to(c, -.33 * dx, -.16 * dy - 6 * grip, -.7 * dx, -.8 * dy - 5 * grip, -dx,
                               -dy);
            rgba(c, 0x131328, .32 * grip);
            cairo_fill(c);
        };
        fold(81, -26);
        fold(56, 14);
        fold(-67, -24);
        fold(56, 46);
        volume(c, x + 31, y - 43, 48, 28, 0x151426, .40 * grip);
    }
    cairo_translate(c, x, y);
    cairo_rotate(c, a[2] * degree);
    cairo_translate(c, -193, -399);
    fingers(c, cue, false);
    // Cel 7, with the edge of the shirt excluded.
    cairo_move_to(c, 148, 406);
    cairo_curve_to(c, 165, 397, 168, 393, 176, 386);
    cairo_curve_to(c, 177, 367, 182, 355, 187, 344);
    cairo_curve_to(c, 191, 341, 197, 334, 200, 330);
    cairo_curve_to(c, 204, 325, 213, 331, 221, 330);
    cairo_curve_to(c, 227, 324, 235, 328, 241, 333);
    cairo_curve_to(c, 243, 337, 240, 342, 241, 346);
    cairo_curve_to(c, 250, 350, 251, 356, 247, 366);
    cairo_curve_to(c, 251, 372, 249, 380, 246, 384);
    cairo_curve_to(c, 246, 395, 238, 399, 227, 407);
    cairo_close_path(c);
    cairo_set_source_surface(c, board, 0, -836);
    cairo_fill(c);
    fingers(c, cue, true);
}
} // namespace ren
