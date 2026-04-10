#include <forge/runtime/thread_pool.h>
#include <forge/core/logger.h>

namespace forge {

// ── Constructor ──
ForgeThreadPool::ForgeThreadPool(uint32_t thread_count)
{
    // Auto-detect core count if 0
    if (thread_count == 0) {
        thread_count = std::thread::hardware_concurrency();
        // hardware_concurrency can return 0 if it can't detect — fallback to 4
        if (thread_count == 0) {
            thread_count = 4;
        }
    }

    m_thread_count = thread_count;

    FORGE_LOG_INFO("ThreadPool", "Starting " + std::to_string(m_thread_count) + " worker threads");

    // Spawn the workers
    for (uint32_t i = 0; i < m_thread_count; ++i) {
        m_workers.emplace_back(&ForgeThreadPool::worker_loop, this);
    }
}

// ── Destructor ──
ForgeThreadPool::~ForgeThreadPool()
{
    // Signal all workers to stop
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_running = false;
    }

    // Wake ALL waiting workers so they can check m_running and exit
    m_condition.notify_all();

    // Wait for every worker to finish its current task and exit
    for (auto& worker : m_workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }

    FORGE_LOG_INFO("ThreadPool", "All worker threads stopped");
}

// ── The Worker Loop ──
void ForgeThreadPool::worker_loop()
{
    while (true) {
        std::function<void()> task;

        {
            // Wait until there's a task OR we're shutting down
            std::unique_lock<std::mutex> lock(m_mutex);

            m_condition.wait(lock, [this]() {
                return !m_running || !m_tasks.empty();
            });

            // If shutting down AND no tasks left, exit the loop
            if (!m_running && m_tasks.empty()) {
                return;
            }

            // Grab the next task from the front of the queue
            task = std::move(m_tasks.front());
            m_tasks.pop();
        }
        // Mutex is released here — other workers can grab tasks

        // Execute the task outside the lock
        m_active_tasks++;
        task();
        m_active_tasks--;
    }
}

// ── Submit detached (fire-and-forget) ──
void ForgeThreadPool::submit_detached(std::function<void()> task)
{
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        if (!m_running) {
            FORGE_LOG_WARN("ThreadPool", "Rejected task — pool is stopped");
            return;
        }

        m_tasks.push(std::move(task));
    }

    m_condition.notify_one();
}

// ── Accessors ──
uint32_t ForgeThreadPool::thread_count() const
{
    return m_thread_count;
}

size_t ForgeThreadPool::pending_tasks() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_tasks.size();
}

uint32_t ForgeThreadPool::active_tasks() const
{
    return m_active_tasks.load();
}

bool ForgeThreadPool::is_running() const
{
    return m_running.load();
}

} // namespace forge