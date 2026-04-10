#include <forge/core/event_bus.h>
#include <forge/core/logger.h>

namespace forge {

// ── Singleton ──
ForgeEventBus& ForgeEventBus::instance()
{
    static ForgeEventBus bus;
    return bus;
}

// ── Unsubscribe ──
void ForgeEventBus::unsubscribe(SubscriptionID id)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    // Search type-specific subscribers
    for (auto& [type, subs] : m_subscribers) {
        for (auto it = subs.begin(); it != subs.end(); ++it) {
            if (it->id == id) {
                subs.erase(it);
                FORGE_LOG_DEBUG("EventBus", "Unsubscribed ID " + std::to_string(id));
                return;
            }
        }
    }

    // Search wildcard subscribers
    for (auto it = m_wildcard_subscribers.begin(); it != m_wildcard_subscribers.end(); ++it) {
        if (it->id == id) {
            m_wildcard_subscribers.erase(it);
            FORGE_LOG_DEBUG("EventBus", "Unsubscribed wildcard ID " + std::to_string(id));
            return;
        }
    }

    FORGE_LOG_WARN("EventBus", "Attempted to unsubscribe unknown ID " + std::to_string(id));
}

// ── Subscribe to all events ──
SubscriptionID ForgeEventBus::subscribe_all(std::function<void(const ForgeEvent&)> handler)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    SubscriptionID id = m_next_id++;

    Subscription sub;
    sub.id = id;
    sub.handler = std::move(handler);

    m_wildcard_subscribers.push_back(std::move(sub));

    FORGE_LOG_DEBUG("EventBus", "Wildcard subscriber added (ID " + std::to_string(id) + ")");
    return id;
}

// ── Total subscriptions ──
size_t ForgeEventBus::total_subscriptions() const
{
    std::lock_guard<std::mutex> lock(m_mutex);

    size_t count = m_wildcard_subscribers.size();
    for (const auto& [type, subs] : m_subscribers) {
        count += subs.size();
    }
    return count;
}

} // namespace forge