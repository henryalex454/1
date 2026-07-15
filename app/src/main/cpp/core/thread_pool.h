#ifndef CORE_THREAD_POOL_H
#define CORE_THREAD_POOL_H

#include <queue>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <vector>
#include <functional>
#include <future>
#include <memory>
#include <stdexcept>

namespace recon::core {

/**
 * A highly robust, thread-safe, bounded capacity queue.
 * Ideal for producer-consumer design of camera frame processing jobs.
 */
template <typename T>
class BoundedQueue {
public:
    explicit BoundedQueue(size_t max_capacity) : max_capacity_(max_capacity), shutdown_(false) {}

    ~BoundedQueue() {
        shutdown();
    }

    void push(T&& item) {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_full_.wait(lock, [this]() { return queue_.size() < max_capacity_ || shutdown_; });

        if (shutdown_) {
            throw std::runtime_error("Queue was shut down; push rejected.");
        }

        queue_.push(std::move(item));
        cv_empty_.notify_one();
    }

    void push(const T& item) {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_full_.wait(lock, [this]() { return queue_.size() < max_capacity_ || shutdown_; });

        if (shutdown_) {
            throw std::runtime_error("Queue was shut down; push rejected.");
        }

        queue_.push(item);
        cv_empty_.notify_one();
    }

    bool pop(T& item) {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_empty_.wait(lock, [this]() { return !queue_.empty() || shutdown_; });

        if (queue_.empty() && shutdown_) {
            return false; // Queue shut down cleanly, no more items
        }

        item = std::move(queue_.front());
        queue_.pop();
        cv_full_.notify_one();
        return true;
    }

    bool try_pop(T& item) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (queue_.empty() || shutdown_) {
            return false;
        }

        item = std::move(queue_.front());
        queue_.pop();
        cv_full_.notify_one();
        return true;
    }

    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }

    bool empty() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.empty();
    }

    void shutdown() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (shutdown_) return;
            shutdown_ = true;
        }
        cv_empty_.notify_all();
        cv_full_.notify_all();
    }

    bool is_shutdown() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return shutdown_;
    }

private:
    std::queue<T> queue_;
    size_t max_capacity_;
    mutable std::mutex mutex_;
    std::condition_variable cv_empty_;
    std::condition_variable cv_full_;
    bool shutdown_;
};

/**
 * High-performance ThreadPool for offloading computation to multiple background cores.
 */
class ThreadPool {
public:
    explicit ThreadPool(size_t num_threads = 4);
    ~ThreadPool();

    /**
     * Submit a task to the pool and get a std::future representing the result.
     */
    template <class F, class... Args>
    auto enqueue(F&& f, Args&&... args)
        -> std::future<typename std::invoke_result<F, Args...>::type> {
        
        using return_type = typename std::invoke_result<F, Args...>::type;

        auto task = std::make_shared<std::packaged_task<return_type()>>(
            std::bind(std::forward<F>(f), std::forward<Args>(args)...)
        );

        std::future<return_type> res = task->get_future();
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            if (stop_) {
                throw std::runtime_error("ThreadPool has been stopped; cannot enqueue new tasks.");
            }
            tasks_.emplace([task]() { (*task)(); });
        }
        cv_task_.notify_one();
        return res;
    }

    void shutdown();
    size_t getNumWorkers() const { return workers_.size(); }

private:
    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> tasks_;
    
    mutable std::mutex queue_mutex_;
    std::condition_variable cv_task_;
    bool stop_;
};

} // namespace recon::core

#endif // CORE_THREAD_POOL_H
