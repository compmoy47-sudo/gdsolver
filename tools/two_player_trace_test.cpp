#include "dp/two_player_trace.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static void writeText(const fs::path& path, const std::string& text) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out << text;
    if (!out) throw std::runtime_error("could not write " + path.string());
}

static std::vector<std::string> readLines(const fs::path& path) {
    std::ifstream in(path);
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(line);
    }
    return lines;
}

int main() {
    const fs::path dir = fs::temp_directory_path() / "gdsolver-two-player-trace-test";
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir);

    try {
        const fs::path trace = dir / "trace.csv";
        const fs::path ghost = dir / "ghost.csv";
        writeText(trace,
            "tick,x,y,act\r\n"
            "10,0,0,0\r\n"
            "12,1,0,1\r\n"
            "13,2,0,1\r\n"
            "16,3,0,0\r\n");

        if (!dp::writeTraceGhostLevels(trace.string(), ghost.string())) {
            std::cerr << "valid trace was rejected\n";
            return 1;
        }
        const std::vector<std::string> expected = {
            "10,0", "11,0", "12,1", "13,1", "14,1", "15,1", "16,0"
        };
        if (readLines(ghost) != expected) {
            std::cerr << "ghost schedule did not preserve levels across trace gaps\n";
            return 2;
        }

        writeText(trace, "tick,x,y,button\n10,0,0,1\n");
        if (dp::writeTraceGhostLevels(trace.string(), ghost.string()) || fs::exists(ghost)) {
            std::cerr << "trace without act column should be rejected and cleaned up\n";
            return 3;
        }

        writeText(trace, "tick,x,y,act\n");
        if (dp::writeTraceGhostLevels(trace.string(), ghost.string()) || fs::exists(ghost)) {
            std::cerr << "empty trace should be rejected and cleaned up\n";
            return 4;
        }

        writeText(trace, "tick,x,y,act\n10,0,0,1\n10,1,0,0\n");
        if (dp::writeTraceGhostLevels(trace.string(), ghost.string()) || fs::exists(ghost)) {
            std::cerr << "duplicate ticks should be rejected and cleaned up\n";
            return 5;
        }

        fs::remove_all(dir, ec);
        std::cout << "two-player trace schedule tests passed\n";
        return 0;
    } catch (const std::exception& e) {
        fs::remove_all(dir, ec);
        std::cerr << e.what() << '\n';
        return 10;
    }
}
