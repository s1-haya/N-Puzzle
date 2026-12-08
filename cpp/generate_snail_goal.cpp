#include <stdexcept>
#include <vector>
#include "npuzzle.h"

std::vector<int> generate_snail_goal(int size) {
    if (size < 3) {
        throw std::invalid_argument("Board size must be at least 3");
    }

    const int n = size * size;
    std::vector<int> board(static_cast<std::size_t>(n), 0);

    int top = 0;
    int bottom = size - 1;
    int left = 0;
    int right = size - 1;
    int number = 1;

    while (top <= bottom && left <= right) {
        // Move right
        for (int col = left; col <= right; ++col) {
            board[static_cast<std::size_t>(top * size + col)] = number++;
        }
        ++top;

        // Move down
        for (int row = top; row <= bottom; ++row) {
            board[static_cast<std::size_t>(row * size + right)] = number++;
        }
        --right;

        // Move left
        if (top <= bottom) {
            for (int col = right; col >= left; --col) {
                board[static_cast<std::size_t>(bottom * size + col)] = number++;
            }
            --bottom;
        }

        // Move up
        if (left <= right) {
            for (int row = bottom; row >= top; --row) {
                board[static_cast<std::size_t>(row * size + left)] = number++;
            }
            ++left;
        }
    }

    for (int& value : board) {
        if (value == n) {
            value = 0;
        }
    }

    return board;
}