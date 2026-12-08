#include "npuzzle.h"

#include <cstddef>

int MisplacedTiles::calculate(const State& state, const State& goal, int size) const {
    (void)size;
    int count = 0;
    for (std::size_t position = 0; position < state.size(); ++position) {
        int tile = state[position];
        if (tile != 0 && tile != goal[position]) {
            ++count;
        }
    }
    return count;
}