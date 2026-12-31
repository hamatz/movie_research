#pragma once
struct Board {
    Art art;
    std::map<int, Mark> marks;
    Board(string file) : art((file + ".png").c_str(), 3, 3) {
        std::ifstream in(file + ".tsv");
        string row;
        while (getline(in, row)) {
            std::istringstream s(row);
            Mark a;
            int k;
            if (s >> k >> a.x >> a.y >> a.ang >> a.w >> std::hex >> a.rgb >> std::dec >> a.tearX >>
                a.tearY)
                marks[k] = a;
        }
        if (marks.size() != 9 || art.w != 418 || art.h != 418)
            exit(8);
    }
};
struct Key {
    int n;
    string board;
    int k;
    double x, y, z;
};
struct Plan {
    std::map<int, Key> keys;
    double flash[4734]{};
    Plan(const char* path) {
        std::ifstream in(path), ts("scores/timeline.tsv");
        string row;
        while (getline(in, row)) {
            if (row.empty() || row[0] == '#')
                continue;
            std::istringstream s(row);
            Key k;
            if (!(s >> k.n >> k.board >> k.k >> k.x >> k.y >> k.z) ||
                (!keys.empty() && k.n <= keys.rbegin()->first) || k.z < 1. || k.z > 4 || k.k < 1 ||
                k.k > 9) {
                std::cerr << "Invalid key " << row << "\n";
                exit(4);
            }
            keys.emplace(k.n, k);
        }
        int count = 0, n, j;
        double u, q, fr;
        while (getline(ts, row)) {
            std::istringstream s(row);
            if (!(s >> n >> j >> u >> q >> fr) || n != count || n >= 4608)
                exit(6);
            ++count;
            flash[n + 126] = fr;
        }
        if (count != 4608 || keys.empty())
            exit(7);
    }
    Key at(int n) {
        auto it = keys.upper_bound(n);
        if (it == keys.begin())
            exit(5);
        auto b = std::prev(it)->second;
        if (it != keys.end()) {
            auto a = it->second;
            if (b.board == a.board && a.k == b.k) {
                double v = ramp(n, b.n, a.n);
                b.x += v * (a.x - b.x);
                b.y += v * (a.y - b.y);
                b.z += v * (a.z - b.z);
            }
        }
        return b;
    }
};
