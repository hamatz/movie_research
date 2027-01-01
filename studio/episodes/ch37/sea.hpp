#pragma once
#include "cast/ren/dialogue.hpp"
void remember(C* c, Art& sky, Board& boy, Plan& plan, const Vowel& key) {
    int n = key.n;
    double t = n / 24.;
    // A held drawing keeps the eye line, jaw and teeth registered between
    // syllables. Mouth timing still comes from the current exposure.
    bool moving = std::getenv("STUDIO_MOTION");
    auto b = plan.at(moving ? 1822 : n);
    auto m = boy.marks.at(b.k);
    sky.draw(c);
    cairo_save(c);
    cairo_scale(c, F / W, F / W);
    sparkle(c, t, 754, 458, 266, 242, .36);
    ren::Acting acting;
    if (moving) {
        acting = {direction::posture(n), b.n, true};
        acting.body.place(c, 462, 425, b.z, m.x, m.y);
    } else {
        double lean = ramp(n, 1814, 1847), catchUp = ramp(n, 1820, 1836);
        double x = 462 + 75 * lean + 31 * catchUp;
        double y = 425 - 9 * ramp(n, 1812, 1819) + 23 * ramp(n, 1819, 1832) + 2.25 * sin(t * 3.47 + .2);
        cairo_translate(c, x - b.z * m.x, y - b.z * m.y);
        cairo_scale(c, b.z, b.z);
    }
    ren::articulate(c, boy, b.k, m, key, ren::declaration(b.k), acting);
    double blinkLight = pow(.5 + .5 * sin(5.6 * t), 2);
    if (moving) {
        shine(c, 244, 174, .28 + .42 * blinkLight, .57);
        shine(c, 325, 185, .45 - .31 * blinkLight, .42);
    } else
        shine(c, m.x - 32, m.y - 84, .19 + .31 * blinkLight, .41);
    cairo_restore(c);
    dust(c, t, 1, .93);
    if (plan.flash[n] > .0001) {
        rgba(c, 0xfff5de, plan.flash[n]);
        cairo_paint(c);
    }
}
