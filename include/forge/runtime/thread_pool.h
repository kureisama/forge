#pragma once

#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <future>
#include <atomic>
#include <cstdint>

namespace forge {

class ForgeThreadPool {
public:
    // Creates the pool with a specific number of worker threads.
    // If thread_count is 0, uses hardware_concurrency (number of CPU cores).
    explicit ForgeThreadPool(uint32_t thread_count = 0);

    // Destructor — signals all threads to stop and joins them
    ~ForgeThreadPool();

    // Delete copy/move — pool owns threads, can't be duplicated
    ForgeThreadPool(const ForgeThreadPool&) = delete;
    ForgeThreadPool& operator=(const ForgeThreadPool&) = delete;
    ForgeThreadPool(ForgeThreadPool&&) = delete;
    ForgeThreadPool& operator=(ForgeThreadPool&&) = delete;

    // Submit a task and get a future for its result.
    // Usage:
    //   auto future = pool.submit([]() { return 42; });
    //   int result = future.get();  // blocks until done
    template<typename F, typename... Args>
    auto submit(F&& func, Args&&... args) -> std::future<std::invoke_result_t<F, Args...>>;

    // Submit a fire-and-forget task (no return value needed)
    void submit_detached(std::function<void()> task);

    // How many worker threads are running
    uint32_t thread_count() const;

    // How many tasks are waiting in the queue
    size_t pending_tasks() const;

    // How many tasks are currently being executed
    uint32_t active_tasks() const;

    // Is the pool still accepting work?
    bool is_running() const;

private:
    // The function each worker thread runs in a loop
    void worker_loop();

    std::vector<std::thread> m_workers;
    std::queue<std::function<void()>> m_tasks;

    mutable std::mutex m_mutex;
    std::condition_variable m_condition;

    std::atomic<bool> m_running{true};
    std::atomic<uint32_t> m_active_tasks{0};
    uint32_t m_thread_count{0};
};

// ══════════════════════════════════════════════════════════
// Template implementation (must be in header)
// ══════════════════════════════════════════════════════════

template<typename F, typename... Args>
auto ForgeThreadPool::submit(F&& func, Args&&... args)
    -> std::future<std::invoke_result_t<F, Args...>>
{
    using ReturnType = std::invoke_result_t<F, Args...>;

    // Package the task: wraps the callable + args into a shared_ptr
    // so it can be stored in the queue and moved between threads.
    auto task = std::make_shared<std::packaged_task<ReturnType()>>(
        std::bind(std::forward<F>(func), std::forward<Args>(args)...)
    );

    // Get the future BEFORE pushing — once the task moves into
    // the queue, another thread could execute it immediately.
    std::future<ReturnType> future = task->get_future();

    {
        std::lock_guard<std::mutex> lock(m_mutex);

        if (!m_running) {
            throw std::runtime_error("Cannot submit to a stopped ForgeThreadPool");
        }

        // Wrap in a void lambda so it fits in the queue
        m_tasks.push([task]() { (*task)(); });
    }

    // Wake one waiting worker
    m_condition.notify_one();
    return future;
}

} // namespace forge