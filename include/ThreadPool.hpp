#pragma once
#include <thread>
#include <functional>
#include <vector>
#include <queue>
#include <condition_variable>
#include <mutex>

class ThreadPool {
public:
    ThreadPool(size_t nThreads);
    ~ThreadPool();

    void enqueue(std::function<void()> task);

private:
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> tasks;

    std::mutex mtx;
    std::condition_variable cv;
    bool stop = false;

    void workerLoop();
};
