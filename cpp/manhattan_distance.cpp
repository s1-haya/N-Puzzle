#include "npuzzle.h"

#include <algorithm>
#include <cstdlib>
#include <iterator>

int ManhattanDistance::calculate(const State& state, const State& goal, int size) const {
    int distance = 0;
    for (std::size_t index = 0; index < state.size(); ++index) {
        int tile = state[index];
        if (tile == 0) {
            continue;
        }

        auto it = std::find(goal.begin(), goal.end(), tile);
        int goal_index = static_cast<int>(std::distance(goal.begin(), it));
        if (static_cast<int>(index) == goal_index) {
            continue;
        }

        int curr_row = static_cast<int>(index) / size;
        int curr_col = static_cast<int>(index) % size;
        int goal_row = goal_index / size;
        int goal_col = goal_index % size;
        distance += std::abs(goal_col - curr_col) + std::abs(goal_row - curr_row);
    }

    return distance;
}