#include "npuzzle.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <typeinfo>
#include <utility>

SearchAlgorithm::SearchAlgorithm(State start, State goal, HeuristicFunction& heuristic, int size)
    : start(std::move(start)),
      goal(std::move(goal)),
      heuristic(heuristic),
      size(size),
      open_set(),
      closed_set(),
      maximum_states(0),
      g_score{{this->start, 0}},
      h_score{{this->start, this->heuristic.calculate(this->start, this->goal, this->size)}},
      came_from{} {
    open_set.push(g_score[this->start] + h_score[this->start], h_score[this->start], this->start);
}

void SearchAlgorithm::_print_output() {
    std::cout << "Complexity in time: " << open_set.get_total_states_selected() << "\n";
    std::cout << "Complexity in size: " << maximum_states << "\n";
    std::cout << "Number of moves: " << g_score[goal] << "\n";
    std::cout << "The ordered sequence of states:\n";
    for (const auto& current_state : _reconstruct_solvable_path()) {
        std::cout << "Step" << g_score[current_state] << ": (";
        for (std::size_t i = 0; i < current_state.size(); ++i) {
            if (i > 0) std::cout << ", ";
            std::cout << current_state[i];
        }
        std::cout << ")\n";
        print_board(current_state);
    }
}

std::vector<State> SearchAlgorithm::_reconstruct_solvable_path() {
    State current_state = goal;
    std::vector<State> ordered_sequence;
    while (current_state != start) {
        ordered_sequence.insert(ordered_sequence.begin(), current_state);
        current_state = came_from[current_state];
    }
    ordered_sequence.insert(ordered_sequence.begin(), start);
    return ordered_sequence;
}

std::vector<State> SearchAlgorithm::_get_neighbors(const State& state) {
    auto it = std::find(state.begin(), state.end(), 0);
    int zero_index = static_cast<int>(std::distance(state.begin(), it));
    int zero_row = zero_index / size;
    int zero_col = zero_index % size;

    std::vector<State> neighbors;
    std::vector<std::pair<int, int>> directions = {
        {zero_row - 1, zero_col},
        {zero_row + 1, zero_col},
        {zero_row, zero_col - 1},
        {zero_row, zero_col + 1}
    };

    for (const auto& direction : directions) {
        int row = direction.first;
        int col = direction.second;
        if (0 <= row && row < size && 0 <= col && col < size) {
            int neighbor_index = row * size + col;
            State new_state = state;
            std::swap(new_state[zero_index], new_state[neighbor_index]);
            neighbors.push_back(new_state);
        }
    }
    return neighbors;
}

int SearchAlgorithm::_get_inversions_count(const State& state) {
    int count = 0;
    for (std::size_t i = 0; i < state.size(); ++i) {
        if (state[i] == 0) {
            continue;
        }
        for (std::size_t j = i + 1; j < state.size(); ++j) {
            if (state[j] == 0) {
                continue;
            }
            if (state[i] > state[j]) {
                count += 1;
            }
        }
    }
    return count;
}

int SearchAlgorithm::_get_invariant(const State& state) {
    int inversions = _get_inversions_count(state);

    if (size % 2 == 0) {
        auto it = std::find(state.begin(), state.end(), 0);
        int zero_row = static_cast<int>(std::distance(state.begin(), it)) / size;
        inversions += zero_row;
    }

    return inversions % 2;
}

bool SearchAlgorithm::_is_solvable() {
    return _get_invariant(start) == _get_invariant(goal);
}

void SearchAlgorithm::run() {
    _configure_weights();
    if (!_is_solvable()) {
        std::cout << "The puzzle is not solvable. Because the invariant of the start state is different from the invariant of the goal state.\n";
        throw std::runtime_error("1");
    }
    while (!open_set.empty()) {
        auto [_, current_state] = open_set.pop();

        if (closed_set.find(current_state) != closed_set.end()) {
            continue;
        }

        if (current_state == goal) {
            _print_output();
            return;
        }

        closed_set.insert(current_state);

        for (const auto& neighbor : _get_neighbors(current_state)) {
            int neighbor_g_score = g_score[current_state] + 1;
            auto it = g_score.find(neighbor);
            double prev_g = (it == g_score.end())
                ? std::numeric_limits<double>::infinity()
                : static_cast<double>(it->second);
            if (static_cast<double>(neighbor_g_score) >= prev_g) {
                continue;
            }
            came_from[neighbor] = current_state;
            g_score[neighbor] = neighbor_g_score;
            if (h_weight == 0) {
                h_score[neighbor] = 0;
            } else {
                h_score[neighbor] = heuristic.calculate(
                    neighbor,
                    goal,
                    size
                );
            }

            double f_score = g_weight * g_score[neighbor] + h_weight * h_score[neighbor];
            open_set.push(
                f_score,
                h_score[neighbor],
                neighbor
            );
        }
        maximum_states = std::max(maximum_states, open_set.size() + closed_set.size());
    }
}

void SearchAlgorithm::print_info() {
    std::cout << "Starting A* algorithm from ";
    for (std::size_t i = 0; i < start.size(); ++i) {
        if (i > 0) std::cout << ", ";
        std::cout << start[i];
    }
    std::cout << " to ";
    for (std::size_t i = 0; i < goal.size(); ++i) {
        if (i > 0) std::cout << ", ";
        std::cout << goal[i];
    }
    std::cout << " using " << typeid(heuristic).name() << " heuristic\n";
    std::cout << "Initial open set: " << open_set.get_total_states_selected() << " states\n";
    std::cout << "Initial closed set: " << closed_set.size() << "\n";
    std::cout << "Start: \n";
    print_board(start);
    std::cout << "Goal: \n";
    print_board(goal);
}

void SearchAlgorithm::print_board(const State& state) {
    for (int row = 0; row < size; ++row) {
        int row_start = row * size;
        int row_end = row_start + size;
        for (int i = row_start; i < row_end; ++i) {
            if (i > row_start) std::cout << " ";
            std::cout << state[i];
        }
        std::cout << "\n";
    }
}