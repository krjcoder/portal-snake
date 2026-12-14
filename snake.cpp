#include <chrono>
#include <cstdlib>
#include <ctime>
#include <deque>
#include <iostream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#ifdef _WIN32
#define NOMINMAX
#include <conio.h>
#include <windows.h>
#else
#include <termios.h>
#include <unistd.h>
#include <sys/select.h>
#endif

// ---------- Terminal setup and non-blocking input ----------
#ifdef _WIN32
struct Terminal {
    Terminal() {
        HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode = 0;
        GetConsoleMode(out, &mode);
        SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        std::cout << "\033[2J\033[?25l";          // clear, hide cursor
    }
    ~Terminal() { std::cout << "\033[?25h"; }     // show cursor
    int readKey() { return _kbhit() ? _getch() : -1; }
};
#else
struct Terminal {
    termios original{};
    Terminal() {
        tcgetattr(STDIN_FILENO, &original);
        termios raw = original;
        raw.c_lflag &= ~(ICANON | ECHO | ISIG);   // no Enter, no echo
        tcsetattr(STDIN_FILENO, TCSANOW, &raw);
        std::cout << "\033[2J\033[?25l";
    }
    ~Terminal() {
        tcsetattr(STDIN_FILENO, TCSANOW, &original);
        std::cout << "\033[?25h" << std::flush;
    }
    int readKey() {
        fd_set set;
        FD_ZERO(&set);
        FD_SET(STDIN_FILENO, &set);
        timeval none{0, 0};
        if (select(STDIN_FILENO + 1, &set, nullptr, nullptr, &none) <= 0) return -1;
        unsigned char c;
        return read(STDIN_FILENO, &c, 1) == 1 ? c : -1;
    }
};
#endif

// ---------- Game ----------
const int SIZE = 20;              // includes the walls; playable cells are 1..18
const int START_DELAY = 100;      // ms per frame
const int MIN_DELAY = 50;         // speed cap

enum Direction { STOP, LEFT, RIGHT, UP, DOWN };
using Point = std::pair<int, int>;

struct Game {
    Point head{SIZE / 2, SIZE / 2};
    Point fruit;
    std::deque<Point> tail;
    std::vector<Point> obstacles;
    Direction dir = STOP;         // requested direction
    Direction lastMoved = STOP;   // direction actually travelled
    int score = 0;
    int delay = START_DELAY;
    bool over = false;

    Game() { spawn(fruit); }

    bool inTail(Point p) const {
        for (const auto& t : tail) if (t == p) return true;
        return false;
    }

    bool isObstacle(Point p) const {
        for (const auto& o : obstacles) if (o == p) return true;
        return false;
    }

    // Puts 'out' on a random empty cell. Returns false if there is none.
    bool spawn(Point& out, int minDistance = 0) {
        std::vector<Point> free;
        for (int y = 1; y < SIZE - 1; ++y)
            for (int x = 1; x < SIZE - 1; ++x) {
                Point p{x, y};
                int distance = std::abs(x - head.first) + std::abs(y - head.second);
                if (p != head && p != fruit && distance >= minDistance &&
                    !inTail(p) && !isObstacle(p))
                    free.push_back(p);
            }
        if (free.empty()) return false;
        out = free[std::rand() % free.size()];
        return true;
    }

    // Compare with lastMoved so two fast key presses can't reverse the snake.
    void steer(int key) {
        if ((key == 'w' || key == 'W') && lastMoved != DOWN) dir = UP;
        if ((key == 's' || key == 'S') && lastMoved != UP) dir = DOWN;
        if ((key == 'a' || key == 'A') && lastMoved != RIGHT) dir = LEFT;
        if ((key == 'd' || key == 'D') && lastMoved != LEFT) dir = RIGHT;
    }

    void update() {
        if (dir == STOP) return;

        Point next = head;
        if (dir == LEFT) --next.first;
        if (dir == RIGHT) ++next.first;
        if (dir == UP) --next.second;
        if (dir == DOWN) ++next.second;
        lastMoved = dir;

        // Portal mode: leaving one side brings you out the other
        if (next.first == 0) next.first = SIZE - 2;
        if (next.first == SIZE - 1) next.first = 1;
        if (next.second == 0) next.second = SIZE - 2;
        if (next.second == SIZE - 1) next.second = 1;

        bool ate = (next == fruit);

        // Shift the body: old head goes on the front, back comes off unless eating
        tail.push_front(head);
        if (!ate) tail.pop_back();
        head = next;

        if (inTail(head) || isObstacle(head)) {
            over = true;
            return;
        }

        if (ate) {
            ++score;
            if (delay > MIN_DELAY) delay -= 2;
            if (!spawn(fruit)) { over = true; return; }   // board is full
            if (score % 5 == 0) {
                Point block;
                if (spawn(block, 4)) obstacles.push_back(block);
            }
        }
    }

    void draw() const {
        std::string frame = "\033[H";   // cursor to top-left
        for (int y = 0; y < SIZE; ++y) {
            for (int x = 0; x < SIZE; ++x) {
                Point p{x, y};
                char c = ' ';
                if (x == 0 || x == SIZE - 1 || y == 0 || y == SIZE - 1) c = '#';
                else if (p == head) c = 'O';
                else if (p == fruit) c = '*';
                else if (inTail(p)) c = 'o';
                else if (isObstacle(p)) c = 'X';
                frame += c;
                frame += ' ';           // makes cells look roughly square
            }
            frame += '\n';
        }
        frame += "Score: " + std::to_string(score) + "   WASD move, Q quit\n";
        std::cout << frame << std::flush;   // one write per frame, less flicker
    }
};

int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    Terminal terminal;
    Game game;

    while (!game.over) {
        game.draw();

        for (int key; (key = terminal.readKey()) != -1;) {
            if (key == 'q' || key == 'Q' || key == 3) game.over = true;  // 3 = Ctrl+C
            else game.steer(key);
        }

        if (!game.over) game.update();
        std::this_thread::sleep_for(std::chrono::milliseconds(game.delay));
    }

    game.draw();
    std::cout << "Game over! Final score: " << game.score << '\n';
}
