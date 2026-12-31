#pragma once
#include "cast/aoi/eyes.hpp"
#include "cast/aoi/unspoken.hpp"

inline void inspect(C* c, Desk& head, int n, int pose, bool silent = false) {
    static const studio::EyeAction action(direction::setting("STUDIO_ACTION"));
    static const auto sockets = studio::readSockets("aoi/sockets.tsv");
    const int local = direction::frame(n);
    // A speaking pose already has a mouth and a tilted portrait has its
    // own painted lip contour. Only the silent front cel accepts a reply.
    const auto face = silent && !pose ? action.reaction(local) : studio::Reaction{};
    glance::play(c, head, action, sockets, local, pose, face.cheek * face.weight);
    aoi::unspoken(c, head.now, {989, 638, .046, 43, 0xd29c94, 0, 0}, n, face);
}
