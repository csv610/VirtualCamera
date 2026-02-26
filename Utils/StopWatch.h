#ifndef STOPWATCH_H
#define STOPWATCH_H

#include <chrono>

class StopWatch {
public:
    StopWatch() : running(false), total_duration(std::chrono::duration<double>::zero()) {}

    void start() {
        start_time = std::chrono::steady_clock::now();
        running = true;
    }

    void stop() {
        if (running) {
            auto end_time = std::chrono::steady_clock::now();
            total_duration += end_time - start_time;
            running = false;
        }
    }

    void resume() {
        if (!running) {
            start_time = std::chrono::steady_clock::now();
            running = true;
        }
    }

    void reset() {
        total_duration = std::chrono::duration<double>::zero();
        running = false;
    }

    double getSeconds() const {
        if (running) {
            auto end_time = std::chrono::steady_clock::now();
            return (total_duration + (end_time - start_time)).count();
        }
        return total_duration.count();
    }

private:
    std::chrono::time_point<std::chrono::steady_clock> start_time;
    std::chrono::duration<double> total_duration;
    bool running;
};

#endif // STOPWATCH_H
