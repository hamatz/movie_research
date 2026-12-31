#pragma once
#include "native/core/track.hpp"

namespace studio {
struct Look {
    double x, y, lid, brow, light;
};

class EyeAction {
    Track<5> motion;

  public:
    explicit EyeAction(const std::string& file) : motion(file) {}
    Look at(double frame) const {
        auto [x, y, lid, brow, light] = motion.sample(frame);
        if (lid < 0 || lid > 1 || light < 0 || light > 1)
            throw std::runtime_error("Invalid eyelid or catchlight");
        return {x, y, lid, brow, light};
    }
};

struct Socket {
    double x, y, roll;
};
using Pair = std::array<Socket, 2>;

inline std::vector<Pair> readSockets(const std::string& filename) {
    std::ifstream input(filename);
    std::vector<Pair> poses;
    size_t index;
    while (input >> index) {
        if (index != poses.size())
            throw std::runtime_error("Socket IDs must be sequential");
        Pair pair;
        for (auto& eye : pair) {
            if (!(input >> eye.x >> eye.y >> eye.roll))
                throw std::runtime_error(filename);
        }
        poses.push_back(pair);
    }
    if (poses.empty() || !input.eof())
        throw std::runtime_error("Invalid sockets: " + filename);
    return poses;
}
} // namespace studio
