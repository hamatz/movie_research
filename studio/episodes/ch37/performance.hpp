#pragma once
#include "lips.hpp"
#include "cast/articulation.hpp"
#include "cast/ren/expression.hpp"

Performance sheet;
const studio::Gesture<5>& renAction() {
    static const studio::Gesture<5> gesture(direction::setting("STUDIO_ACTION"));
    return gesture;
}
void directEyes(C* c, Art& art, int n, Head pose) {
    eyesRen(c, art, pose, renAction(), direction::frame(n), n);
}

Head speaker(const std::string& tag) {
    if (tag == "call")
        return Head::Call;
    if (tag == "answer")
        return Head::Reply;
    if (tag == "search" || tag == "sea")
        return Head::Aoi;
    if (tag == "rain")
        return Head::Small;
    if (tag == "plea")
        return Head::Plea;
    if (tag == "sorry")
        return Head::Sorry;
    throw std::runtime_error("Unknown portrait: " + tag);
}

// Synchronize additional neck tension with the local consonants.
double tension(const Performance::Clip& cue, int f) {
    if (cue.tag == "call")
        return .17 * ramp(f, 1, 5) * ramp(f, 16, 6);
    if (cue.tag == "answer")
        return .14 * ramp(f, 1, 6) * ramp(f, 11, 6);
    if (cue.tag == "plea")
        return .21 * ramp(f, 0, 5) * ramp(f, 12, 6) + .11 * ramp(f, 35, 43);
    return 0;
}
void perform(C* c, Art& art, Mark m, int n, int index = 0) {
    const auto* cue = sheet.at(n);
    if (!cue)
        throw std::runtime_error("Missing phrase at " + std::to_string(n));
    int f = n - cue->a;
    double weight = 1.;
    if (cue->tag == "search")
        weight = ramp(f, 7, 10);
    if (cue->tag == "sea")
        weight = ramp(f, 7, 11) * ramp(f, 41, 37);
    if (cue->tag == "sorry")
        weight = ramp(f, 4, 7);
    if (cue->tag == "call")
        weight = ramp(f, 0, 3);
    if (cue->tag == "rain")
        weight = ramp(f, 28, 25);
    auto beat = sheet.pose(n);
    double throat = throatTone(sheet, cue->a, n) + tension(*cue, f);
    speak(c, art, m, index, speaker(cue->tag), beat, weight, throat);
}
