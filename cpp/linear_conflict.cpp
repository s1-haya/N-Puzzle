#include "npuzzle.h"

#include <algorithm>
#include <cstdlib>
#include <vector>

int LinearConflict::_min_tiles_to_remove(const std::vector<int>& sequence) {
    if (sequence.empty()) {
        return 0;
    }
    std::vector<int> lengths(sequence.size(), 1);
    for (std::size_t index = 0; index < sequence.size(); ++index) {
        for (std::size_t previous = 0; previous < index; ++previous) {
            if (sequence[previous] < sequence[index]) {
                lengths[index] = std::max(lengths[index], lengths[previous] + 1);
            }
        }
    }
    int max_len = *std::max_element(lengths.begin(), lengths.end());
    return static_cast<int>(sequence.size()) - max_len;
}

int LinearConflict::calculate(const State& state, const State& goal, int size) const {
    int manhattan = 0;
    int conflicts = 0;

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
        manhattan += std::abs(goal_col - curr_col) + std::abs(goal_row - curr_row);
    }

    for (int row = 0; row < size; ++row) {
        std::vector<int> goal_columns;
        for (int col = 0; col < size; ++col) {
            int tile = state[static_cast<std::size_t>(row * size + col)];
            if (tile != 0) {
                auto it = std::find(goal.begin(), goal.end(), tile);
                int goal_index = static_cast<int>(std::distance(goal.begin(), it));
                if (goal_index / size == row) {
                    goal_columns.push_back(goal_index % size);
                }
            }
        }
        conflicts += _min_tiles_to_remove(goal_columns);
    }

    for (int col = 0; col < size; ++col) {
        std::vector<int> goal_rows;
        for (int row = 0; row < size; ++row) {
            int tile = state[static_cast<std::size_t>(row * size + col)];
            if (tile != 0) {
                auto it = std::find(goal.begin(), goal.end(), tile);
                int goal_index = static_cast<int>(std::distance(goal.begin(), it));
                if (goal_index % size == col) {
                    goal_rows.push_back(goal_index / size);
                }
            }
        }
        conflicts += _min_tiles_to_remove(goal_rows);
    }

    return manhattan + 2 * conflicts;
}