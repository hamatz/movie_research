#pragma once
#include "native/actors/speech.hpp"

// Express the edit's choice of angle and smile in the brush's own units.
inline LipStyle lipStyle(int shot) {
    LipStyle s;
    switch (shot) {
    case 33:
        s.lightInk = false;
        s.profile = 1;
        s.edge = .926;
        break;
    case 39:
        s.profile = -1;
        s.edge = .965;
        s.ink = .84;
        s.compressed = true;
        break;
    case 41:
        s.smile = .091;
        break;
    case 42:
        s.lightInk = false;
        break;
    case 44:
        s.smile = .205;
        break;
    case 47:
        s.lightInk = false;
        s.profile = 1;
        s.compressed = true;
        break;
    case 49:
        s.smile = .19;
        s.gloss = .27;
        break;
    case 57:
        s.smile = .225;
        break;
    case 58:
        s.lightInk = false;
        s.profile = 1;
        s.edge = 1.053;
        s.vertical = .062;
        s.corner = .052;
        s.smile = .108;
        break;
    }
    return s;
}
inline void drawn(C* c, const Sound& q, double width) {
    drawLips(c, q, width, lipStyle(q.cut));
}
