#pragma once

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace dp {

// Convert a per-tick trace ("act" column) into the sparse ghost-level file consumed by
// ghostLevelAt(). Fill missing ticks with the last observed button level so the ghost
// holds its previous input exactly as it did in the recorded run.
inline bool writeTraceGhostLevels(const std::string& tracePath, const std::string& ghostPath) {
    // Never let a stale schedule survive a failed conversion.
    std::remove(ghostPath.c_str());
    std::ifstream trace(tracePath);
    if (!trace) return false;

    std::string header;
    if (!std::getline(trace, header)) return false;

    int actColumn = -1;
    {
        std::stringstream columns(header);
        std::string name;
        int column = 0;
        while (std::getline(columns, name, ',')) {
            if (!name.empty() && name.back() == '\r') name.pop_back();
            if (name == "act") actColumn = column;
            ++column;
        }
    }
    if (actColumn < 0) return false;

    std::ofstream ghost(ghostPath, std::ios::trunc);
    if (!ghost) return false;

    std::string line;
    long long previousTick = -1;
    int previousLevel = 0;
    size_t rows = 0;
    auto fail = [&]() {
        ghost.close();
        std::remove(ghostPath.c_str());
        return false;
    };

    while (std::getline(trace, line)) {
        std::vector<std::string> cells;
        std::stringstream row(line);
        std::string cell;
        while (std::getline(row, cell, ',')) cells.push_back(cell);
        if (cells.empty() || static_cast<size_t>(actColumn) >= cells.size()) continue;

        const long long tick = std::atoll(cells[0].c_str());
        const int level = std::atoi(cells[static_cast<size_t>(actColumn)].c_str()) > 0 ? 1 : 0;
        // A trace is one row per simulation tick. Duplicate or reversed ticks would make
        // the ghost timeline ambiguous; reject it instead of silently shifting the schedule.
        if (previousTick >= 0 && tick <= previousTick) return fail();

        if (previousTick >= 0 && tick > previousTick + 1) {
            for (long long fill = previousTick + 1; fill < tick; ++fill) {
                ghost << fill << ',' << previousLevel << '\n';
            }
        }
        ghost << tick << ',' << level << '\n';
        if (!ghost) return fail();

        previousTick = tick;
        previousLevel = level;
        ++rows;
    }

    ghost.close();
    if (rows == 0 || !ghost) {
        std::remove(ghostPath.c_str());
        return false;
    }
    return true;
}

}  // namespace dp
