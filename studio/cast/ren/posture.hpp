#pragma once
#include "native/actors/posture.hpp"

namespace ren {
// The jaw and tear coordinates belong to the rigid head. The neck, collar
// and sleeves share an attachment below it. Coordinates are on one 418px cel.
struct Acting {
    studio::Posture body;
    int drawing = -1;
    bool close = false;

    void sample(int cel, double& x, double& y) const {
        if (drawing < 0)
            return;
        double collar = close ? 227. : 186.;
        if (y > collar - 48) {
            // Keep the descending jaw out of the collar even at full opening.
            double neck = ramp(x, close ? 70 : 90, close ? 163 : 165);
            double edge = collar + neck * (close ? 8 : 20) + .56 * clamp(x - 157., 0., 121.);
            double weight = ramp(y, edge - 41 + 45 * neck, edge + 17 + 42 * neck);
            x -= weight * body.shoulderX;
            y -= weight * body.shoulderY;
        }
        if (body.effort == 0 || y < 75 || y > 192)
            return;
        // The outer corner stays anchored. Lift the inner brow as the upper
        // lid tightens. Do not move the pupils, tear line or highlights.
        auto press = [&](double cx, double cy, double w, double h, double side) {
            double u = (x - cx) / w, v = (y - cy) / h;
            if (std::abs(u) >= 1.2 || v < -3.1 || v > .27)
                return;
            double alpha = ramp(std::abs(u), 1.2, .46);
            double lid = ramp(v, .27, -.82) * ramp(v, -1.69, -1.);
            double brow = ramp(v, -3.1, -2.16) * ramp(v, -1.12, -1.98);
            y -= body.effort * alpha * h * (.22 * lid - .27 * brow * clamp(.7 + side * u, 0., 1.));
        };
        if (close) {
            press(239, 162, 30, 14, 1);
            press(323, 175, 17, 12, -1);
        } else {
            bool low = cel == 6;
            press(low ? 235 : 251, low ? 153 : 138, 23, 11, 1);
            press(low ? 302 : 312, low ? 164 : 148, 14, 10, -1);
        }
    }
};
} // namespace ren
