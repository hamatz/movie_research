#pragma once
#include "cast/articulation.hpp"
#include "native/actors/look.hpp"

namespace aoi {
// A wordless reaction uses the same portrait, hinge and brush as dialogue.
// Smile pulls each corner up a different amount; the jaw can keep descending
// for a beat even as the lips start to meet. No teeth on the intake of breath.
inline void unspoken(C* c, Art& head, Mark mark, int absolute, const studio::Reaction& pose) {
    if (pose.weight <= 0)
        return;
    auto [smile, part, jaw, cheek, weight] = pose;
    double width = .972 + .098 * smile - .13 * part;
    double bend = .079 - .312 * smile - .055 * part;
    Beat quiet{
        absolute, {width, .209 * part, .104 * jaw, .13 * part, bend, 0., 0., 0., -.072 * smile}, ""};
    speak(c, head, mark, 0, Head::Aoi, quiet, weight, .068 * jaw);
}
} // namespace aoi
