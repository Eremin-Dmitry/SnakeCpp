#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <deque>
#include <iostream>
#include <random>
#include <thread>

#ifdef _WIN32
    #include <conio.h>
    #include <windows.h>
#else
    #include <fcntl.h>
    #include <termios.h>
    #include <unistd.h>
#endif

struct Point {
    int x{};
    int y{};

    bool operator==(const Point& other) const {
        return x == other.x && y == other.y;
    }
};

enum class Direction {
    Up,
    Down,
    Left,
    Right
};

class SnakeGame {
public:
    SnakeGame(int width, int height)
        : width_(width), height_(height), rng_(std::random_device{}()) {
        reset();
    }

    void run() {
        while (!gameOver_) {
            draw();
            handleInput();
            update();
            std::this_thread::sleep_for(std::chrono::milliseconds(speedMs_));
        }

        draw();
        std::cout << "\nGame over! Final score: " << score_ << "\n";
        std::cout << "Press Enter to exit...";
        std::cin.ignore();
        std::cin.get();
    }

private:
    int width_;
    int height_;
    int score_{};
    int speedMs_{120};
    bool gameOver_{};
    Direction direction_{};
    std::deque<Point> snake_;
    Point food_{};
    std::mt19937 rng_;

    void reset() {
        score_ = 0;
        gameOver_ = false;
        direction_ = Direction::Right;
        snake_.clear();

        Point start{width_ / 2, height_ / 2};
        snake_.push_back(start);
        snake_.push_back({start.x - 1, start.y});
        snake_.push_back({start.x - 2, start.y});

        spawnFood();
    }

    void draw() const {
        clearScreen();

        std::cout << "Snake C++ | Score: " << score_ << " | Controls: W A S D, Q - quit\n";

        for (int x = 0; x < width_ + 2; ++x) {
            std::cout << '#';
        }
        std::cout << '\n';

        for (int y = 0; y < height_; ++y) {
            std::cout << '#';
            for (int x = 0; x < width_; ++x) {
                Point current{x, y};

                if (current == snake_.front()) {
                    std::cout << 'O';
                } else if (current == food_) {
                    std::cout << '*';
                } else if (isSnakeBody(current)) {
                    std::cout << 'o';
                } else {
                    std::cout << ' ';
                }
            }
            std::cout << "#\n";
        }

        for (int x = 0; x < width_ + 2; ++x) {
            std::cout << '#';
        }
        std::cout << '\n';
    }

    void handleInput() {
#ifdef _WIN32
        if (!_kbhit()) {
            return;
        }

        int key = _getch();
        if (key == 224) {
            key = _getch();
            switch (key) {
                case 72: setDirection(Direction::Up); break;
                case 80: setDirection(Direction::Down); break;
                case 75: setDirection(Direction::Left); break;
                case 77: setDirection(Direction::Right); break;
                default: break;
            }
            return;
        }
#else
        int key = readKeyNonBlocking();
        if (key == -1) {
            return;
        }
#endif

        switch (key) {
            case 'w':
            case 'W': setDirection(Direction::Up); break;
            case 's':
            case 'S': setDirection(Direction::Down); break;
            case 'a':
            case 'A': setDirection(Direction::Left); break;
            case 'd':
            case 'D': setDirection(Direction::Right); break;
            case 'q':
            case 'Q': gameOver_ = true; break;
            default: break;
        }
    }

    void update() {
        Point newHead = snake_.front();

        switch (direction_) {
            case Direction::Up: --newHead.y; break;
            case Direction::Down: ++newHead.y; break;
            case Direction::Left: --newHead.x; break;
            case Direction::Right: ++newHead.x; break;
        }

        if (hasWallCollision(newHead) || hasSelfCollision(newHead)) {
            gameOver_ = true;
            return;
        }

        snake_.push_front(newHead);

        if (newHead == food_) {
            ++score_;
            if (speedMs_ > 60) {
                speedMs_ -= 3;
            }
            spawnFood();
        } else {
            snake_.pop_back();
        }
    }

    void setDirection(Direction newDirection) {
        if ((direction_ == Direction::Up && newDirection == Direction::Down) ||
            (direction_ == Direction::Down && newDirection == Direction::Up) ||
            (direction_ == Direction::Left && newDirection == Direction::Right) ||
            (direction_ == Direction::Right && newDirection == Direction::Left)) {
            return;
        }

        direction_ = newDirection;
    }

    void spawnFood() {
        std::uniform_int_distribution<int> distX(0, width_ - 1);
        std::uniform_int_distribution<int> distY(0, height_ - 1);

        do {
            food_ = {distX(rng_), distY(rng_)};
        } while (isSnakeBody(food_) || food_ == snake_.front());
    }

    bool hasWallCollision(const Point& point) const {
        return point.x < 0 || point.x >= width_ || point.y < 0 || point.y >= height_;
    }

    bool hasSelfCollision(const Point& point) const {
        return std::find(snake_.begin(), snake_.end(), point) != snake_.end();
    }

    bool isSnakeBody(const Point& point) const {
        return std::find(std::next(snake_.begin()), snake_.end(), point) != snake_.end();
    }

    static void clearScreen() {
#ifdef _WIN32
        system("cls");
#else
        std::cout << "\033[2J\033[1;1H";
#endif
    }

#ifndef _WIN32
    static int readKeyNonBlocking() {
        termios oldTerminal{};
        termios newTerminal{};

        tcgetattr(STDIN_FILENO, &oldTerminal);
        newTerminal = oldTerminal;
        newTerminal.c_lflag &= static_cast<unsigned>(~(ICANON | ECHO));
        tcsetattr(STDIN_FILENO, TCSANOW, &newTerminal);

        int oldFlags = fcntl(STDIN_FILENO, F_GETFL, 0);
        fcntl(STDIN_FILENO, F_SETFL, oldFlags | O_NONBLOCK);

        int character = getchar();

        tcsetattr(STDIN_FILENO, TCSANOW, &oldTerminal);
        fcntl(STDIN_FILENO, F_SETFL, oldFlags);

        return character;
    }
#endif
};

int main() {
    SnakeGame game(30, 15);
    game.run();
    return 0;
}
