#include <exception>
#include <iostream>
#include <memory>
#include "npuzzle.h"

int main(int argc, char* argv[]) {
    try {
        CliArgs args = parse_argument(argc, argv);
        ParsedPuzzle parsed = parse_puzzle_file(args.input);
        State goal = generate_snail_goal(parsed.size);
        std::unique_ptr<HeuristicFunction> heuristic = get_heuristics().at(args.heuristic)();
        AStar astar(parsed.state, goal, *heuristic, parsed.size);
        astar.run();
    } catch (const std::exception&) {
        return 1;
    }
    return 0;
}

// #include <algorithm>
// #include <cstdlib>
// #include <iostream>
// #include <memory>
// #include <numeric>
// #include <sstream>
// #include <stdexcept>
// #include <string>
// #include <vector>

// #include "npuzzle.h"

// namespace {

// // protected メンバ（_reconstruct_solvable_path, _is_solvable）を参照するためのラッパ
// template <typename BaseSolver>
// class InspectableSolver : public BaseSolver {
// public:
//     using BaseSolver::BaseSolver;

//     bool is_solvable() {
//         return this->_is_solvable();
//     }

//     std::vector<State> reconstruct_path() {
//         return this->_reconstruct_solvable_path();
//     }
// };

// struct Snapshot {
//     bool has_moves = false;
//     int moves = 0;
//     std::size_t total_states_selected = 0;
//     std::size_t maximum_states = 0;
//     bool has_path = false;
//     std::size_t path_len = 0;
//     double g_weight = 0.0;
//     double h_weight = 0.0;

//     bool operator==(const Snapshot& other) const noexcept {
//         return has_moves == other.has_moves &&
//                moves == other.moves &&
//                total_states_selected == other.total_states_selected &&
//                maximum_states == other.maximum_states &&
//                has_path == other.has_path &&
//                path_len == other.path_len &&
//                g_weight == other.g_weight &&
//                h_weight == other.h_weight;
//     }

//     bool operator!=(const Snapshot& other) const noexcept {
//         return !(*this == other);
//     }
// };

// template <typename SolverType>
// Snapshot extract_snapshot(InspectableSolver<SolverType>& solver, const State& goal) {
//     Snapshot snap;
//     auto it = solver.g_score.find(goal);
//     if (it != solver.g_score.end()) {
//         snap.has_moves = true;
//         snap.moves = it->second;
//         try {
//             auto path = solver.reconstruct_path();
//             snap.has_path = true;
//             snap.path_len = path.size();
//         } catch (...) {
//             snap.has_path = false;
//             snap.path_len = 0;
//         }
//     }
//     snap.total_states_selected = solver.open_set.get_total_states_selected();
//     snap.maximum_states = solver.maximum_states;
//     snap.g_weight = solver.g_weight;
//     snap.h_weight = solver.h_weight;
//     return snap;
// }

// std::string format_state(const State& s) {
//     std::ostringstream oss;
//     oss << "(";
//     for (std::size_t i = 0; i < s.size(); ++i) {
//         if (i > 0) oss << ", ";
//         oss << s[i];
//     }
//     oss << ")";
//     return oss.str();
// }

// std::string format_snapshot(const Snapshot& snap) {
//     std::ostringstream oss;
//     oss << "moves=" << (snap.has_moves ? std::to_string(snap.moves) : "None")
//         << ", time=" << snap.total_states_selected
//         << ", size=" << snap.maximum_states
//         << ", path_len=" << (snap.has_path ? std::to_string(snap.path_len) : "None")
//         << ", weights=(" << snap.g_weight << ", " << snap.h_weight << ")";
//     return oss.str();
// }

// struct Options {
//     int size = 3;
//     std::string heuristic = "manhattan";
//     std::size_t max_diffs = 10;
//     std::size_t limit = 0; // 0 = 無制限
// };

// Options parse_opts(int argc, char* argv[]) {
//     Options opts;
//     for (int i = 1; i < argc; ++i) {
//         std::string arg = argv[i];
//         if ((arg == "-n" || arg == "--size") && i + 1 < argc) {
//             opts.size = std::stoi(argv[++i]);
//         } else if ((arg == "-H" || arg == "--heuristic") && i + 1 < argc) {
//             opts.heuristic = argv[++i];
//         } else if (arg == "--max-diffs" && i + 1 < argc) {
//             opts.max_diffs = static_cast<std::size_t>(std::stoull(argv[++i]));
//         } else if (arg == "--limit" && i + 1 < argc) {
//             opts.limit = static_cast<std::size_t>(std::stoull(argv[++i]));
//         } else {
//             throw std::invalid_argument("Unknown or incomplete option: " + arg);
//         }
//     }
//     if (opts.size < 2) {
//         throw std::invalid_argument("size must be >= 2");
//     }
//     return opts;
// }

// } // namespace

// int main(int argc, char* argv[]) {
//     std::ios::sync_with_stdio(false);
//     std::cin.tie(nullptr);

//     try {
//         Options opts = parse_opts(argc, argv);
//         if (opts.size >= 4 && opts.limit == 0) {
//             std::cerr << "Warning: size=" << opts.size
//                       << " has huge permutations; consider passing --limit.\n";
//         }

//         const auto& heuristics = get_heuristics();
//         auto h_it = heuristics.find(opts.heuristic);
//         if (h_it == heuristics.end()) {
//             throw std::invalid_argument("Unknown heuristic: " + opts.heuristic);
//         }

//         State goal = generate_snail_goal(opts.size);
//         State state(static_cast<std::size_t>(opts.size * opts.size));
//         std::iota(state.begin(), state.end(), 0);

//         std::size_t total = 0;
//         std::size_t solved_both = 0;
//         std::size_t unsolvable_count = 0;
//         std::size_t error_count = 0;
//         std::size_t diff_count = 0;

//         do {
//             if (opts.limit > 0 && total >= opts.limit) {
//                 break;
//             }
//             if (total % 1000 == 0) {
//                 std::cout << "total = " << total << "\n";
//             }
//             ++total;

//             try {
//                 auto h1 = h_it->second();
//                 auto h2 = h_it->second();

//                 InspectableSolver<AStar> astar(state, goal, *h1, opts.size);
//                 InspectableSolver<Greedy> greedy(state, goal, *h2, opts.size);

//                 if (!astar.is_solvable()) {
//                     ++unsolvable_count;
//                     continue;
//                 }

//                 // run() 内の標準出力を抑制したい場合は streambuf を差し替え可能
//                 std::ostringstream discarded_out;
//                 auto* old_buf = std::cout.rdbuf(discarded_out.rdbuf());
//                 astar.run();
//                 greedy.run();
//                 std::cout.rdbuf(old_buf);

//                 Snapshot astar_snap = extract_snapshot(astar, goal);
//                 Snapshot greedy_snap = extract_snapshot(greedy, goal);

//                 ++solved_both;

//                 if (astar_snap != greedy_snap) {
//                     ++diff_count;
//                     if (diff_count <= opts.max_diffs) {
//                         std::cout << "=== DIFF #" << diff_count
//                                   << " (total=" << total << ", solved=" << solved_both << ") ===\n";
//                         std::cout << "start : " << format_state(state) << "\n";
//                         std::cout << "AStar : " << format_snapshot(astar_snap) << "\n";
//                         std::cout << "Greedy: " << format_snapshot(greedy_snap) << "\n";
//                     }
//                 }
//             } catch (const std::exception& e) {
//                 ++error_count;
//                 if (error_count <= 5) {
//                     std::cerr << "[ERROR #" << error_count << "] state=" << format_state(state)
//                               << " -> " << e.what() << "\n";
//                 }
//             }
//         } while (std::next_permutation(state.begin(), state.end()));

//         std::cout << "--------------------------------------------------\n";
//         std::cout << "チェック数          : " << total << "\n";
//         std::cout << "両方とも完走した数  : " << solved_both << "\n";
//         std::cout << "解けない盤面数      : " << unsolvable_count << "\n";
//         std::cout << "例外発生数          : " << error_count << "\n";
//         std::cout << "差が出たパターン数  : " << diff_count << "\n";
//     } catch (const std::exception& e) {
//         std::cerr << e.what() << "\n";
//         return 1;
//     }

//     return 0;
// }