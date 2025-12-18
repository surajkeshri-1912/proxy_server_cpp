#include "ThreadPool.hpp"

ThreadPool::ThreadPool(size_t n) {
    for (size_t i = 0; i < n; i++)
        workers.emplace_back([this]{ workerLoop(); });
}

ThreadPool::~ThreadPool() {
    {
        std::unique_lock lock(mtx);
        stop = true;
    }
    cv.notify_all();
    for (auto &t : workers) t.join();
}

void ThreadPool::enqueue(std::function<void()> task) {
    {
        std::unique_lock lock(mtx);
        tasks.push(task);
    }
    cv.notify_one();
}

void ThreadPool::workerLoop() {
    while (true) {
        std::function<void()> task;

        {
            std::unique_lock lock(mtx);
            cv.wait(lock, [this]{ return stop || !tasks.empty(); });

            if (stop && tasks.empty())
                return;

            task = std::move(tasks.front());
            tasks.pop();
        }

        task();
    }
}
