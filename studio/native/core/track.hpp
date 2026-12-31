#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace studio {
// A motion starts at frame 0 of the shot. Time before/after the action holds
// the first/last pose. One key is a valid stationary performance.
template <size_t N> class Track {
  public:
    using Values = std::array<double, N>;

    explicit Track(const std::string& path) {
        std::ifstream file(path);
        if (!file)
            throw std::runtime_error("Missing motion: " + path);
        read(file, path, nullptr);
    }

    // Optionally stop at a named section. Every section has its own clock
    // and key spacing, so a mouth can start or stop between eye exposures.
    Track(std::istream& file, const std::string& label, std::string* nextSection = nullptr) {
        read(file, label, nextSection);
    }

  private:
    void read(std::istream& file, const std::string& path, std::string* nextSection) {
        std::string line;
        for (int i = 1; std::getline(file, line); ++i) {
            auto error = [&] {
                throw std::runtime_error("Invalid motion: " + path + ":" + std::to_string(i));
            };
            std::istringstream row(line);
            row >> std::ws;
            if (row.eof() || row.peek() == '#')
                continue;
            if (nextSection && row.peek() == '[') {
                if (!(row >> *nextSection))
                    error();
                break;
            }
            Key key{};
            if (!(row >> key.frame))
                error();
            if (keys.empty() ? key.frame != 0 : key.frame <= keys.back().frame)
                error();
            for (auto& v : key.value)
                if (!(row >> v) || !std::isfinite(v))
                    error();
            keys.push_back(key);
        }
        if (keys.empty())
            throw std::runtime_error("Empty motion: " + path);
    }

  public:
    Values sample(double frame) const {
        auto next = std::lower_bound(keys.begin(), keys.end(), frame,
                                     [](const Key& k, double t) { return k.frame < t; });
        if (next == keys.end())
            return keys.back().value;
        if (next == keys.begin() || frame == next->frame)
            return next->value;
        const auto& prev = *(next - 1);
        const double x = (frame - prev.frame) / (next->frame - prev.frame);
        const double ease = x * x * (3. - 2. * x);
        Values result;
        for (size_t i = 0; i < N; ++i) {
            result[i] = prev.value[i] + (next->value[i] - prev.value[i]) * ease;
        }
        return result;
    }

  private:
    struct Key {
        int frame;
        Values value;
    };
    std::vector<Key> keys;
};
} // namespace studio
