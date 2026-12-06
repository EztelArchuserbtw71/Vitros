#pragma once
#include <chrono>
#include <deque>
#include <random>
#include <utility>

#include "programs/PredefinedProgram.h"

// Demonstrates: Inheritance from PredefinedProgram + Polymorphism. A real-time game on the same
// OnUpdate/OnRender loop as the editor and clock, with non-blocking keyboard input.
class Snake : public PredefinedProgram {
public:
    void OnUpdate() override;
    void OnRender() override;

protected:
    void OnStart(const Args& args) override;

private:
    using Cell = std::pair<int, int>;  // x, y
    static constexpr int kWidth = 30;
    static constexpr int kHeight = 15;

    void ReadInput();
    void PlaceFood();
    bool Occupied(const Cell& c) const;

    std::deque<Cell> body;  // front = head
    Cell food{0, 0};
    int dx = 1, dy = 0;
    int nextDx = 1, nextDy = 0;
    int score = 0;
    bool gameOver = false;
    std::chrono::steady_clock::time_point gameOverAt;
    std::mt19937 rng{std::random_device{}()};
};
