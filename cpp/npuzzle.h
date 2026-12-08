#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <queue>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

using State = std::vector<int>;

struct StateHash {
    std::size_t operator()(const State& s) const noexcept {
        std::size_t seed = s.size();
        for (int x : s) {
            seed ^= static_cast<std::size_t>(x) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
        }
        return seed;
    }
};

struct CliArgs {
    std::string input;
    std::string heuristic = "manhattan";
};

struct ParsedPuzzle {
    int size;
    State state;
};

struct OpenNode {
    double f_score;
    int h_score;
    std::size_t order;
    State state;
};

struct OpenNodeCompare {
    bool operator()(const OpenNode& a, const OpenNode& b) const noexcept {
        if (a.f_score != b.f_score) return a.f_score > b.f_score;
        if (a.h_score != b.h_score) return a.h_score > b.h_score;
        return a.order > b.order;
    }
};

class OpenSet {
public:
    std::priority_queue<OpenNode, std::vector<OpenNode>, OpenNodeCompare> _heap;
    std::size_t _order = 0;
    std::size_t states_selected = 0;

    void push(double f_score, int h_score, const State& state);
    std::pair<double, State> pop();
    std::size_t size() const noexcept;
    bool empty() const noexcept;
    std::size_t get_total_states_selected() const noexcept;
};

class HeuristicFunction {
public:
    virtual ~HeuristicFunction() = default;
    virtual int calculate(const State& state, const State& goal, int size) const = 0;
};

class ManhattanDistance : public HeuristicFunction {
public:
    int calculate(const State& state, const State& goal, int size) const override;
};

class MisplacedTiles : public HeuristicFunction {
public:
    int calculate(const State& state, const State& goal, int size) const override;
};

class LinearConflict : public HeuristicFunction {
private:
    static int _min_tiles_to_remove(const std::vector<int>& sequence);

public:
    int calculate(const State& state, const State& goal, int size) const override;
};

using HeuristicFactory = std::function<std::unique_ptr<HeuristicFunction>()>;

const std::unordered_map<std::string, HeuristicFactory>& get_heuristics();

CliArgs parse_argument(int argc, char* argv[]);
ParsedPuzzle parse_puzzle_file(const std::string& path);
State generate_snail_goal(int size);

class SearchAlgorithm {
public:
    State start;
    State goal;
    HeuristicFunction& heuristic;
    int size;

    OpenSet open_set;
    std::unordered_set<State, StateHash> closed_set;
    std::size_t maximum_states = 0;
    std::unordered_map<State, int, StateHash> g_score;
    std::unordered_map<State, int, StateHash> h_score;
    std::unordered_map<State, State, StateHash> came_from;

    double g_weight = 1.0;
    double h_weight = 1.0;

    SearchAlgorithm(State start, State goal, HeuristicFunction& heuristic, int size);
    virtual ~SearchAlgorithm() = default;
    void run();
    void print_info();
    void print_board(const State& state);

protected:
    virtual void _configure_weights() {}
    void _print_output();
    std::vector<State> _reconstruct_solvable_path();
    std::vector<State> _get_neighbors(const State& state);
    int _get_inversions_count(const State& state);
    int _get_invariant(const State& state);
    bool _is_solvable();
};

class AStar : public SearchAlgorithm {
public:
    using SearchAlgorithm::SearchAlgorithm;
protected:
    void _configure_weights() override {
        g_weight = 1.0;
        h_weight = 1.0;
    }
};

class Greedy : public SearchAlgorithm {
public:
    using SearchAlgorithm::SearchAlgorithm;
protected:
    void _configure_weights() override {
        g_weight = 0.0;
        h_weight = 1.0;
    }
};

class UniformCost : public SearchAlgorithm {
public:
    using SearchAlgorithm::SearchAlgorithm;
protected:
    void _configure_weights() override {
        g_weight = 1.0;
        h_weight = 0.0;
    }
};