#include "npuzzle.h"

#include <utility>

void OpenSet::push(double f_score, int h_score, const State& state) {
    _heap.push(OpenNode{f_score, h_score, _order++, state});
}

std::pair<double, State> OpenSet::pop() {
    OpenNode top = _heap.top();
    _heap.pop();
    ++states_selected;
    return {top.f_score, std::move(top.state)};
}

std::size_t OpenSet::size() const noexcept {
    return _heap.size();
}

bool OpenSet::empty() const noexcept {
    return _heap.empty();
}

std::size_t OpenSet::get_total_states_selected() const noexcept {
    return states_selected;
}