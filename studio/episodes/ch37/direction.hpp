#pragma once
#include "native/camera/lens.hpp"
#include <cstdlib>
#include "native/actors/posture.hpp"

namespace direction {
// One process per shot. All scene-specific files live in the private project.
inline std::string setting(const char* name) {
    const char* value = std::getenv(name);
    if (!value || !*value)
        throw std::runtime_error(std::string("Missing ") + name);
    return value;
}
inline int frame(int absolute) {
    static const int start = std::stoi(setting("STUDIO_START"));
    return absolute - start;
}
inline studio::Posture posture(int absolute) {
    static const studio::UpperBody action(setting("STUDIO_MOTION"));
    return action.at(frame(absolute));
}
inline void frameShot(cairo_t* c, int absolute) {
    static const studio::Camera camera(setting("STUDIO_CAMERA"));
    camera.at(frame(absolute)).apply(c);
}
} // namespace direction
