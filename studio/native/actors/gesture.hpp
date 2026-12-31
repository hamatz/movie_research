#pragma once
#include "native/core/track.hpp"

namespace studio {
// Several movements can overlap, e.g. the brow is still lifting when
// the pupil settles. Each beat adds a change in the actor's local space.
template <size_t N> class Gesture {
    using Values = std::array<double, N>;
    struct Beat {
        int begin, peak, release;
        Values change;
    };
    std::vector<Beat> beats;

    static double weight(double frame, int start, int end) {
        if (start == end)
            return 1.;
        double x = std::clamp((frame - start) / (end - start), 0., 1.);
        return x * x * (3. - 2. * x);
    }

  public:
    explicit Gesture(const std::string& path) {
        std::ifstream input(path);
        std::string line;
        for (int i = 1; std::getline(input, line); ++i) {
            auto error = [&] {
                throw std::runtime_error("Invalid beat: " + path + ":" + std::to_string(i));
            };
            std::istringstream row(line);
            row >> std::ws;
            if (row.eof() || row.peek() == '#')
                continue;
            Beat cue{};
            if (!(row >> cue.begin >> cue.peak >> cue.release) || cue.begin < 0 ||
                cue.peak < cue.begin || (cue.begin == cue.peak && cue.begin != 0) ||
                (cue.release != -1 && cue.release <= cue.peak))
                error();
            for (auto& v : cue.change)
                if (!(row >> v) || !std::isfinite(v))
                    error();
            beats.push_back(cue);
        }
        if (beats.empty())
            throw std::runtime_error("Empty gesture: " + path);
    }

    Values sample(double frame) const {
        Values result{};
        for (auto& b : beats) {
            double amount = weight(frame, b.begin, b.peak);
            if (b.release != -1)
                amount -= weight(frame, b.peak, b.release);
            for (size_t i = 0; i < N; ++i)
                result[i] += b.change[i] * amount;
        }
        return result;
    }
};
} // namespace studio
