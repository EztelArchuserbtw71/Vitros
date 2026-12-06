#include "programs/apps/Snake.h"

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

#include "platform/Console.h"

void Snake::OnStart(const Args& args) {
    ExpectArgs(args, 0, 0, "snake");
    body = {{kWidth / 2, kHeight / 2}, {kWidth / 2 - 1, kHeight / 2}, {kWidth / 2 - 2, kHeight / 2}};
    PlaceFood();
    SetTickRate(std::chrono::milliseconds(120));
    Console::Clear();
    Console::ShowCursor(false);
}

bool Snake::Occupied(const Cell& c) const { return std::find(body.begin(), body.end(), c) != body.end(); }

void Snake::PlaceFood() {
    std::vector<Cell> free;
    for (int y = 0; y < kHeight; ++y)
        for (int x = 0; x < kWidth; ++x)
            if (!Occupied({x, y})) free.push_back({x, y});
    if (free.empty()) {  // board full: you win
        gameOver = true;
        gameOverAt = std::chrono::steady_clock::now();
        return;
    }
    food = free[std::uniform_int_distribution<std::size_t>(0, free.size() - 1)(rng)];
}

void Snake::ReadInput() {
    while (Console::KeyPressed()) {
        int key = Console::GetKey();
        if (key == 0 || key == 224) key = 1000 + Console::GetKey();  // arrow keys arrive as two codes
        switch (key) {
            case 'w': case 'W': case 1072: nextDx = 0; nextDy = -1; break;
            case 's': case 'S': case 1080: nextDx = 0; nextDy = 1; break;
            case 'a': case 'A': case 1075: nextDx = -1; nextDy = 0; break;
            case 'd': case 'D': case 1077: nextDx = 1; nextDy = 0; break;
            case 'q': case 'Q': case 27: Exit(); break;
            default: break;
        }
    }
    if (nextDx != -dx || nextDy != -dy) {  // can't reverse into yourself
        dx = nextDx;
        dy = nextDy;
    }
}

void Snake::OnUpdate() {
    if (gameOver) {
        // Ignore keys for a moment so the key you were holding when you died doesn't skip the screen.
        if (Console::KeyPressed()) {
            Console::GetKey();
            if (std::chrono::steady_clock::now() - gameOverAt > std::chrono::milliseconds(700)) Exit();
        }
        return;
    }
    ReadInput();

    Cell head{body.front().first + dx, body.front().second + dy};
    bool eating = head == food;
    if (!eating) body.pop_back();  // the tail moves away first, so chasing your tail is legal
    if (head.first < 0 || head.first >= kWidth || head.second < 0 || head.second >= kHeight || Occupied(head)) {
        gameOver = true;
        gameOverAt = std::chrono::steady_clock::now();
        return;
    }
    body.push_front(head);
    if (eating) {
        score += 10;
        PlaceFood();
    }
}

void Snake::OnRender() {
    std::vector<std::string> grid(kHeight, std::string(kWidth, ' '));
    grid[food.second][food.first] = '*';
    for (const auto& [x, y] : body) grid[y][x] = 'o';
    grid[body.front().second][body.front().first] = '@';

    std::string frame = "VIRTOS Snake   score: " + std::to_string(score) + "   (WASD/arrows, Q to quit)\n";
    frame += '+' + std::string(kWidth, '-') + "+\n";
    for (const auto& row : grid) frame += '|' + row + "|\n";
    frame += '+' + std::string(kWidth, '-') + "+\n";
    if (gameOver) frame += "GAME OVER! Final score: " + std::to_string(score) + "   press any key\n";

    Console::MoveCursor(0, 0);
    std::cout << frame << std::flush;
    Console::ClearToEnd();
}
