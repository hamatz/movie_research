#pragma once
#include "native/actors/speech.hpp"
#include "native/actors/performance.hpp"
#include "cast/jaw.hpp"
struct P {
    double x, y;
};
void pointAt(C* c, P u) {
    cairo_move_to(c, u.x, u.y);
}
void to(C* c, P a, P b, P t) {
    cairo_curve_to(c, a.x, a.y, b.x, b.y, t.x, t.y);
}

void volume(C* c, double x, double y, double w, double h, int color, double a) {
    cairo_save(c);
    cairo_translate(c, x, y);
    cairo_scale(c, w, h);
    auto g = cairo_pattern_create_radial(0, 0, 0, 0, 0, 1);
    stop(g, 0, color, a);
    stop(g, .50, color, a * .57);
    stop(g, 1, color, 0);
    cairo_set_source(c, g);
    dot(c, 0, 0, 1);
    cairo_pattern_destroy(g);
    cairo_restore(c);
}
// The art direction uses a single tapered ink edge at rest, warm half-tones
// inside the mouth, and a broken glint beneath the lower lip. Units below
// are local to the width of each actor's mouth, before the camera transform.
void paintMouth(C* c, const Beat& k, Head h) {
    arch::Maxilla row(c, k.f);
    bool girl = h == Head::Aoi || h == Head::Small || h == Head::Sorry;
    auto [w, g, j, r, f, upper, lower, tongue, slant] = k.v;
    double opening = ramp(g, .0, .21), stress = ramp(g, .3, 1.);
    double line = h == Head::Small ? .064 : girl ? .036 : .039;
    // When the teeth separate, the upper lip still belongs to the maxilla.
    // At a labial closure the chin can hang below the sealed lips.
    double lead = clamp(j - .4 * g, -.1, .28);
    double up = -g * (girl ? .355 : .329) - f * .5 - j * .09, lo = up + g + .142 * lead * opening;
    // When the lips part only a little, let the upper lip draw up off the biting edge.
    up -= (girl ? .021 : .065) * ramp(upper, .086, .34) * (1. - ramp(g, .31, .69)) * ramp(g, .10, .235);
    if (!girl)
        up += .028 * ramp(g, .71, 1.35);
    double corner = (girl ? .58 : .73) * f - .059 * g + (girl ? 0 : .01);
    double shift = row.purse(r, g) - (girl ? -.02 : .067) * j;
    int ink = girl ? 0x6d3a43 : 0x48252b;
    cairo_save(c);
    cairo_set_line_join(c, CAIRO_LINE_JOIN_ROUND);
    cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
    cairo_translate(c, shift, j * (girl ? .145 : .21));
    cairo_rotate(c, (girl ? -.041 : .066) * j);
    double ax = girl ? .018 : .058, side = girl ? -1 : 1;
    P l{-w * (1 + ax), corner - slant}, b{w * (1 - ax), corner + slant};
    if (!girl) {
        b.y -= .65 * slant;
        l.y += .029 * stress;
    }
    double radius = clamp(.15 + .52 * r + .17 * stress, .11, .81);
    double u1 = (w * (.54 + .47 * radius)), u2 = (w * (.61 + .47 * radius));
    double left = up + (l.y - up) * (.35 - .60 * radius);
    double right = up + (b.y - up) * (.28 - .65 * radius);
    P top{row.bow(w, g, r), up}, bottom{(girl ? -.062 : .16) * w, lo};
    // The corners pull at unequal heights. Front teeth stay fixed to the
    // upper arch while the lower border and tongue follow the mandible.
    auto arch = [&]() {
        pointAt(c, l);
        if (!girl) {
            double a = opening * .70 + .30 * r;
            to(c, {l.x + w * (.36 - .36 * a), l.y - (l.y - up) * (.59 + .05 * a)},
               {top.x - .425 * w, up - .013 * a}, top);
            to(c, {top.x + .318 * (b.x - top.x), top.y + .02 * a},
               {b.x - w * (.342 - .441 * a), b.y - (b.y - up) * (.79 - .017 * a)}, b);
            return;
        }
        to(c, {-u1, left}, {top.x - .30 * (top.x - l.x), top.y - .012 * opening}, top);
        to(c, {top.x + .32 * w, top.y + .008 * opening}, {u2, right}, b);
    };
    auto rim = [&]() {
        if (!girl && r > .57) {
            double t = (lo - b.y);
            to(c, {b.x + .013 * w, b.y + .512 * t}, {bottom.x + .43 * w, lo + .018}, bottom);
            to(c, {bottom.x - .47 * w, lo - .023}, {l.x + .06 * w, l.y + .54 * (lo - l.y)}, l);
            return;
        }
        if (!girl) {
            double inset = (.077 + .13 * stress) * (1 - r * .82);
            P p = {b.x - w * inset, b.y + (lo - b.y) * (.33 + .44 * r)};
            to(c, {b.x + w * .015, b.y + (lo - b.y) * .23}, {b.x - w * .055, p.y + .013 * opening}, p);
            to(c, {p.x - w * (.135 + .075 * r), p.y + .182 * (lo - p.y)},
               {bottom.x + .39 * w, lo + .017 * stress}, bottom);
            to(c, {bottom.x - .3 * w, lo + .03 * stress},
               {l.x + w * (.36 - .086 * r), l.y + (lo - l.y) * (.27 + .43 * r)},
               {l.x + w * .086, l.y + (lo - l.y) * .212});
            to(c, {l.x + w * .02, l.y + (lo - l.y) * .17}, {l.x - w * .03, l.y + .046 * opening}, l);
            return;
        }
        double theta = clamp(.33 + .32 * r + .17 * stress, 0., .9);
        to(c, {b.x + w * (.13 * r - .03), b.y + (bottom.y - b.y) * theta},
           {bottom.x + w * (.33 + .15 * r), bottom.y - .013 * opening}, bottom);
        to(c, {bottom.x - .38 * w, bottom.y + .009 * opening},
           {l.x + w * (.21 - .31 * r), l.y + (bottom.y - l.y) * (.46 + .23 * r)}, l);
    };
    // Soft colour around the vermilion edge. Do not darken Aoi's other
    // features, especially on the large "umi" close-up.
    volume(c, 0, up + .025, w * .93, .108 + .08 * r, 0xa45556, girl ? .26 : .27);
    double light = (girl ? -.16 : .22) * w, low = lo + (girl ? .109 : .124);
    volume(c, .02 * w, low + .006, w * .85, .119 + .07 * j, 0xe38d86, girl ? .27 : .23);
    if (g > .006) {
        arch();
        rim();
        cairo_close_path(c);
        auto cavity = cairo_copy_path(c);
        cairo_save(c);
        cairo_clip(c);
        auto grad = cairo_pattern_create_linear(0, up, 0, lo);
        stop(grad, 0, girl ? 0x4b2335 : 0x331829);
        stop(grad, .51, girl ? 0x702f41 : 0x552331);
        stop(grad, 1, girl ? 0x9d4d57 : 0x81404a);
        cairo_set_source(c, grad);
        cairo_paint(c);
        cairo_pattern_destroy(grad);
        if (g > .05) {
            // The tip lifts for a tap, recedes on a rounded vowel.
            double mouthY = lo - g * (.09 + .43 * tongue);
            double breadth = w * (.74 - .16 * r);
            ellipse(c, .026 * side * w, mouthY + g * .32, breadth, g * .32, girl ? 0xb8626c : 0xae5761,
                    .91, -.024);
            volume(c, .03 * w, mouthY + g * .123, breadth * .77, g * .178, 0xf1998a, .41 * opening);
            ellipse(c, .20 * side * w, mouthY + g * .109, w * .14, g * .019, 0xffab98, .39 * stress,
                    .02);
            row.enamel(c, g, upper, lower, j, lo + j * (girl ? .145 : .21));
        }
        cairo_restore(c);
        cairo_append_path(c, cavity);
        cairo_path_destroy(cavity);
        stroke(c, ink, line * .71, girl ? .82 : .92);
    }
    arch();
    stroke(c, ink, line * (girl ? .93 : 1.07), girl ? .89 : .95);
    if (g < .075) {
        arch();
        cairo_rel_curve_to(c, -w * .45, .032, -w * 1.6, .047, -2 * w, 0);
        cairo_close_path(c);
        rgba(c, 0x924549, .34 * (1. - g / .075));
        cairo_fill(c);
    }
    for (auto end : {l, b}) {
        double q = end.x < 0 ? 1. : -1.;
        ellipse(c, end.x + q * .024, end.y, .051 + .024 * stress,
                line * (girl ? .6 : .85 + .25 * stress), ink, .88, -q * (.16 + .37 * stress));
        if (!girl) {
            volume(c, end.x + q * .027, end.y + .033, .13 + .02 * stress, .077, 0x843f3c, .36);
        }
        if (stress > .08) {
            pointAt(c, {end.x - q * .071, end.y + .034});
            cairo_rel_curve_to(c, -q * .031, -.046, -q * .021, -.105, q * .027, -.139);
            stroke(c, 0x9e5551, .017, .42 * stress);
        }
    }
    double a = .24 + .36 * opening;
    if (girl) {
        ellipse(c, .009 * w, lo + .044, w * .493, .046, 0xc67874, .24);
        ellipse(c, -.038 * w, .005 + up, w * .47, .022, 0x964a50, .175);
    }
    ellipse(c, light, low - .029, w * (.089 + .071 * r), .016, 0xffead6, a, .003 + slant);
    ellipse(c, light + w * .212, low - .039, .026, .016, 0xfff0dd, .61 * a);
    volume(c, .013 * w, lo + .184 + .051 * j, .414 * w, .079, 0x8e4747, girl ? .15 : .37);
    if (!girl) {
        // The crease and reflected light below the lip lag its leading edge.
        double crease = lo + .186 + .061 * j + .071 * lead;
        ellipse(c, w * .055, crease, .29 * w, .041, 0x854036, .19 + .16 * stress, .021);
        volume(c, w * .09, crease + .122, .55 * w, .14, 0xffc994, .13 + .12 * stress);
        double strain = ramp(j, .27, .79);
        volume(c, -1.04 * w, .08, w * .38, .51, 0x833a32, .137 * strain);
        ellipse(c, -.827 * w, -.033, .148, .01, 0xffdbb1, .26 * strain, -.55);
    }
    cairo_restore(c);
}

void speak(C* c, Art& art, Mark m, int index, Head h, const Beat& k, double weight, double throat) {
    if (weight < .001)
        return;
    cairo_save(c);
    if (weight < 1)
        cairo_push_group(c);
    lowerFace(c, art, m, index, h, k, throat);
    cairo_save(c);
    cairo_translate(c, m.x, m.y);
    cairo_rotate(c, m.ang);
    cairo_scale(c, m.w, m.w);
    paintMouth(c, k, h);
    cairo_restore(c);
    if (weight < 1) {
        cairo_pop_group_to_source(c);
        cairo_paint_with_alpha(c, weight);
    }
    cairo_restore(c);
}
