#pragma once
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <atomic>
#include <array>
#include <cstddef>

template<typename T, size_t Capacity = 4096>
class LockFreeQueue {
private:
    struct alignas(64) PaddedAtomic {
        std::atomic<size_t> value{0};
    };

    std::array<T, Capacity> buffer;
    PaddedAtomic head;
    PaddedAtomic tail;

public:
    bool tryPush(T item) {
        size_t currentTail = tail.value.load(std::memory_order_relaxed);

        for (;;) {
            size_t nextTail = (currentTail + 1) % Capacity;
            if (nextTail == head.value.load(std::memory_order_acquire)) {
                return false;
            }

            if (tail.value.compare_exchange_weak(currentTail, nextTail,
                    std::memory_order_release, std::memory_order_relaxed)) {
                buffer[currentTail] = std::move(item);
                return true;
            }
        }
    }

    bool tryPop(T& item) {
        size_t currentHead = head.value.load(std::memory_order_relaxed);

        for (;;) {
            if (currentHead == tail.value.load(std::memory_order_acquire)) {
                return false;
            }

            size_t nextHead = (currentHead + 1) % Capacity;
            if (head.value.compare_exchange_weak(currentHead, nextHead,
                    std::memory_order_release, std::memory_order_relaxed)) {
                item = std::move(buffer[currentHead]);
                return true;
            }
        }
    }

    [[nodiscard]] bool empty() const {
        return head.value.load(std::memory_order_acquire) ==
               tail.value.load(std::memory_order_acquire);
    }
};

class ThreadPool {
private:
    std::vector<std::thread> workers;

    LockFreeQueue<std::function<void()>> lockFreeQueue;

    std::mutex fallbackMutex;
    std::condition_variable condition;
    bool stop;

    alignas(64) std::atomic<int> active_tasks;
    alignas(64) std::atomic<bool> hasWork;

public:
    ThreadPool(size_t threads) : stop(false), active_tasks(0), hasWork(false) {
        for (size_t i = 0; i < threads; ++i)
            workers.emplace_back([this] {
                for (;;) {
                    std::function<void()> task;

                    if (lockFreeQueue.tryPop(task)) {
                        task();
                        active_tasks.fetch_sub(1, std::memory_order_release);
                        continue;
                    }

                    {
                        std::unique_lock<std::mutex> lock(this->fallbackMutex);
                        this->condition.wait(lock, [this] {
                            return this->stop || this->hasWork.load(std::memory_order_acquire);
                        });

                        if (this->stop && lockFreeQueue.empty()) return;
                        this->hasWork.store(false, std::memory_order_release);
                    }

                    if (lockFreeQueue.tryPop(task)) {
                        task();
                        active_tasks.fetch_sub(1, std::memory_order_release);
                    }
                }
            });
    }

    template<class F>
    void enqueue(F&& f) {
        active_tasks.fetch_add(1, std::memory_order_release);
        lockFreeQueue.tryPush(std::function<void()>(std::forward<F>(f)));
        hasWork.store(true, std::memory_order_release);
        condition.notify_one();
    }

    void waitFinished() {
        while (active_tasks.load(std::memory_order_acquire) > 0) {
            std::this_thread::yield();
        }
    }

    ~ThreadPool() {
        {
            std::unique_lock<std::mutex> lock(fallbackMutex);
            stop = true;
        }
        condition.notify_all();
        for (std::thread& worker : workers) {
            worker.join();
        }
    }
};
