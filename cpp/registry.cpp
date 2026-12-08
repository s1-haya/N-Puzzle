#include "npuzzle.h"

const std::unordered_map<std::string, HeuristicFactory>& get_heuristics() {
    static const std::unordered_map<std::string, HeuristicFactory> heuristics = {
        {"manhattan", []() { return std::make_unique<ManhattanDistance>(); }},
        {"misplaced", []() { return std::make_unique<MisplacedTiles>(); }},
        {"linear_conflict", []() { return std::make_unique<LinearConflict>(); }},
    };
    return heuristics;
}