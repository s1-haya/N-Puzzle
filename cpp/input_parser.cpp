#include "npuzzle.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

CliArgs parse_argument(int argc, char* argv[]) {
    CliArgs args;
    bool has_input = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-i" || arg == "--input") {
            if (i + 1 >= argc) {
                throw std::invalid_argument("Missing value for " + arg);
            }
            args.input = argv[++i];
            has_input = true;
        } else if (arg == "-H" || arg == "--heuristic") {
            if (i + 1 >= argc) {
                throw std::invalid_argument("Missing value for " + arg);
            }
            std::string h = argv[++i];
            if (h != "manhattan" && h != "misplaced" && h != "linear_conflict") {
                throw std::invalid_argument("Invalid heuristic choice: " + h);
            }
            args.heuristic = std::move(h);
        } else if (arg == "-h" || arg == "--help") {
            std::cout << "Usage: " << argv[0]
                      << " -i INPUT [-H {manhattan,misplaced,linear_conflict}]\n";
            std::exit(0);
        } else {
            throw std::invalid_argument("Unknown argument: " + arg);
        }
    }

    if (!has_input) {
        throw std::invalid_argument("The following arguments are required: -i/--input");
    }

    return args;
}

static std::string trim_ws(const std::string& s) {
    const auto first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const auto last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

ParsedPuzzle parse_puzzle_file(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open puzzle file: " + path);
    }

    std::vector<std::string> lines;
    std::string raw_line;
    while (std::getline(file, raw_line)) {
        const auto comment_pos = raw_line.find('#');
        std::string without_comment = (comment_pos == std::string::npos)
            ? raw_line
            : raw_line.substr(0, comment_pos);
        std::string content = trim_ws(without_comment);
        if (!content.empty()) {
            lines.push_back(std::move(content));
        }
    }

    if (lines.empty()) {
        throw std::invalid_argument("Puzzle file is empty");
    }

    int size = 0;
    try {
        std::size_t idx = 0;
        size = std::stoi(lines[0], &idx);
        std::string rest = trim_ws(lines[0].substr(idx));
        if (!rest.empty()) {
            throw std::invalid_argument("First noncomment line must be an integer size");
        }
    } catch (const std::exception&) {
        throw std::invalid_argument("First noncomment line must be an integer size");
    }

    if (size < 3) {
        throw std::invalid_argument("Board size must be at least 3");
    }
    if (static_cast<int>(lines.size()) - 1 != size) {
        throw std::invalid_argument(
            "Expected " + std::to_string(size) + " board rows, got " +
            std::to_string(lines.size() - 1)
        );
    }

    const int total_tiles = size * size;
    std::vector<int> values;
    values.reserve(static_cast<std::size_t>(total_tiles));
    std::unordered_set<int> seen;
    seen.reserve(static_cast<std::size_t>(total_tiles));

    for (std::size_t r = 1; r < lines.size(); ++r) {
        const int row_number = static_cast<int>(r);
        std::istringstream iss(lines[r]);
        std::vector<std::string> tokens;
        std::string token;
        while (iss >> token) {
            tokens.push_back(token);
        }

        if (static_cast<int>(tokens.size()) != size) {
            throw std::invalid_argument(
                "Row " + std::to_string(row_number) + " must contain " +
                std::to_string(size) + " numbers, got " + std::to_string(tokens.size())
            );
        }

        for (const auto& tok : tokens) {
            int val = 0;
            try {
                std::size_t idx = 0;
                val = std::stoi(tok, &idx);
                if (idx != tok.size()) {
                    throw std::invalid_argument("Non-integer tile");
                }
            } catch (const std::exception&) {
                throw std::invalid_argument(
                    "Row " + std::to_string(row_number) + " contains a noninteger tile"
                );
            }

            if (val < 0 || val >= total_tiles) {
                throw std::invalid_argument(
                    "Tiles must contain every integer from 0 to " +
                    std::to_string(total_tiles - 1) + " exactly once"
                );
            }
            if (!seen.insert(val).second) {
                throw std::invalid_argument(
                    "Tiles must contain every integer from 0 to " +
                    std::to_string(total_tiles - 1) + " exactly once"
                );
            }
            values.push_back(val);
        }
    }

    if (static_cast<int>(seen.size()) != total_tiles) {
        throw std::invalid_argument(
            "Tiles must contain every integer from 0 to " +
            std::to_string(total_tiles - 1) + " exactly once"
        );
    }

    return ParsedPuzzle{size, std::move(values)};
}