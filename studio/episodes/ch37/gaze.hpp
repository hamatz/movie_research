#pragma once
#include "cast/aoi/eyes.hpp"

inline void inspect(C* c, Desk& head, int n, int pose) {
    static const studio::EyeAction action(direction::setting("STUDIO_ACTION"));
    static const auto sockets = studio::readSockets("aoi/sockets.tsv");
    glance::play(c, head, action, sockets, direction::frame(n), pose);
}
