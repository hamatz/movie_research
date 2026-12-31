#pragma once
#include "native/core/track.hpp"
#include <optional>

namespace studio {
struct Look {
    double x, y, lid, brow, light;
};

struct Reaction {
    double smile, part, jaw, cheek, weight;
};

class EyeAction {
    Track<5> motion;
    std::optional<Track<5>> face;

    EyeAction(std::ifstream file, const std::string& path, std::string section)
        : motion(file, path, &section) {
        if (section.empty())
            return;
        if (section != "[face]")
            throw std::runtime_error("Unknown motion section: " + section);
        face.emplace(file, path + " [face]");
    }

  public:
    explicit EyeAction(const std::string& file) : EyeAction(std::ifstream(file), file, {}) {}
    Reaction reaction(double frame) const {
        if (!face)
            return {};
        auto values = face->sample(frame);
        for (auto value : values) {
            if (value < 0 || value > 1)
                throw std::runtime_error("Face control outside [0,1]");
        }
        auto [smile, part, jaw, cheek, weight] = values;
        return {smile, part, jaw, cheek, weight};
    }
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
