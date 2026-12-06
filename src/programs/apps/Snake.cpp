#include "programs/apps/Snake.h"

#include <algorithm>
#include <cctype>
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

bool Snake::Occupied(const Cell& c) const {
    return std::find(body.begin(), body.end(), c) != body.end();
}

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
    auto turn = [&](int x, int y) {
        nextDx = x;
        nextDy = y;
    };
    while (Console::KeyPressed()) {
        int key = Console::GetKey();
        bool arrow = key == 0 || key == 224;  // arrow keys arrive as two codes
        if (arrow)
            key = Console::GetKey();
        else
            key = std::tolower(key);

        if (key == (arrow ? 72 : 'w'))
            turn(0, -1);
        else if (key == (arrow ? 80 : 's'))
            turn(0, 1);
        else if (key == (arrow ? 75 : 'a'))
            turn(-1, 0);
        else if (key == (arrow ? 77 : 'd'))
            turn(1, 0);
        else if (!arrow && (key == 'q' || key == 27))
            Exit();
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
    bool hitWall = head.first < 0 || head.first >= kWidth || head.second < 0 || head.second >= kHeight;
    // The tail moves away this tick (unless we eat), so moving onto it is legal: chasing your tail is fine.
    auto bodyEnd = eating ? body.end() : body.end() - 1;
    bool hitSelf = std::find(body.begin(), bodyEnd, head) != bodyEnd;
    if (hitWall || hitSelf) {  // check before moving, so the game-over screen shows the whole snake
        gameOver = true;
        gameOverAt = std::chrono::steady_clock::now();
        return;
    }
    if (!eating) body.pop_back();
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
