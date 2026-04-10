#pragma once

#include <string>
#include <functional>
#include <unordered_map>
#include <vector>
#include <mutex>
#include <any>
#include <typeindex>

namespace forge {

// ── Event base ──
// Every event in Forge inherits from this. The type_name() lets us
// identify events at runtime for logging and debugging.
struct ForgeEvent {
    virtual ~ForgeEvent() = default;
    virtual const char* type_name() const = 0;
};

// ── Subscription handle ──
// Returned when you subscribe. Hold onto it if you ever need to
// unsubscribe later.
using SubscriptionID = uint64_t;

// ── The Event Bus ──
class ForgeEventBus {
public:
    static ForgeEventBus& instance();

    // Delete copy/move
    ForgeEventBus(const ForgeEventBus&) = delete;
    ForgeEventBus& operator=(const ForgeEventBus&) = delete;
    ForgeEventBus(ForgeEventBus&&) = delete;
    ForgeEventBus& operator=(ForgeEventBus&&) = delete;

    // Subscribe to a specific event type.
    // The handler receives a const reference to the event.
    // Returns a SubscriptionID you can use to unsubscribe.
    template<typename T>
    SubscriptionID subscribe(std::function<void(const T&)> handler);

    // Unsubscribe using the ID returned from subscribe().
    void unsubscribe(SubscriptionID id);

    // Publish an event. All handlers subscribed to this event type
    // are called synchronously on the calling thread.
    template<typename T>
    void publish(const T& event);

    // Subscribe to ALL events (wildcard). Useful for logging/debugging.
    // Handler receives the base ForgeEvent reference.
    SubscriptionID subscribe_all(std::function<void(const ForgeEvent&)> handler);

    // Get count of subscribers for a specific event type
    template<typename T>
    size_t subscriber_count() const;

    // Total number of active subscriptions across all types
    size_t total_subscriptions() const;

private:
    ForgeEventBus() = default;
    ~ForgeEventBus() = default;

    // Internal wrapper that erases the handler type so we can store
    // handlers for different event types in the same container.
    struct Subscription {
        SubscriptionID id;
        std::function<void(const ForgeEvent&)> handler;
    };

    // Map from event type → list of subscriptions
    std::unordered_map<std::type_index, std::vector<Subscription>> m_subscribers;

    // Wildcard subscribers (receive every event)
    std::vector<Subscription> m_wildcard_subscribers;

    mutable std::mutex m_mutex;
    SubscriptionID m_next_id = 1;
};

// ══════════════════════════════════════════════════════════
// Template implementations
// ══════════════════════════════════════════════════════════

template<typename T>
SubscriptionID ForgeEventBus::subscribe(std::function<void(const T&)> handler)
{
    static_assert(std::is_base_of_v<ForgeEvent, T>,
        "Event type must inherit from ForgeEvent");

    std::lock_guard<std::mutex> lock(m_mutex);

    SubscriptionID id = m_next_id++;

    // Wrap the typed handler in a type-erased lambda
    Subscription sub;
    sub.id = id;
    sub.handler = [handler](const ForgeEvent& event) {
        handler(static_cast<const T&>(event));
    };

    m_subscribers[std::type_index(typeid(T))].push_back(std::move(sub));
    return id;
}

template<typename T>
void ForgeEventBus::publish(const T& event)
{
    static_assert(std::is_base_of_v<ForgeEvent, T>,
        "Event type must inherit from ForgeEvent");

    std::lock_guard<std::mutex> lock(m_mutex);

    // Notify type-specific subscribers
    auto it = m_subscribers.find(std::type_index(typeid(T)));
    if (it != m_subscribers.end()) {
        for (const auto& sub : it->second) {
            sub.handler(event);
        }
    }

    // Notify wildcard subscribers
    for (const auto& sub : m_wildcard_subscribers) {
        sub.handler(event);
    }
}

template<typename T>
size_t ForgeEventBus::subscriber_count() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_subscribers.find(std::type_index(typeid(T)));
    if (it != m_subscribers.end()) {
        return it->second.size();
    }
    return 0;
}

} // namespace forge