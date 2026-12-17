#include "messaging_v2.hpp"

#include <mutex>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

namespace messaging::v2 {

struct InMemoryAdapter::Impl {
    std::mutex mutex;
    std::unordered_map<std::string, std::vector<MessageCallback>> subscribers;
};

InMemoryAdapter::InMemoryAdapter() : impl_(std::make_unique<Impl>()) {}

InMemoryAdapter::~InMemoryAdapter() = default;

void InMemoryAdapter::connect(const std::string& connection) {
    (void)connection;
    std::lock_guard<std::mutex> lock(impl_->mutex);
    is_connected = true;
}

void InMemoryAdapter::disconnect() {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    is_connected = false;
    impl_->subscribers.clear();
}

void InMemoryAdapter::produce(
    const std::string& topic,
    const std::string& payload,
    const std::string& key
) {
    (void)key;
    std::vector<MessageCallback> callbacks;

    {
        std::lock_guard<std::mutex> lock(impl_->mutex);
        if (!is_connected) {
            throw std::runtime_error("messaging adapter is not connected");
        }

        const auto found = impl_->subscribers.find(topic);
        if (found != impl_->subscribers.end()) {
            callbacks = found->second;
        }
    }

    for (const auto& callback : callbacks) {
        callback(payload);
    }
}

void InMemoryAdapter::consume(const std::string& topic, MessageCallback callback) {
    if (!callback) {
        throw std::invalid_argument("message callback must not be empty");
    }

    std::lock_guard<std::mutex> lock(impl_->mutex);
    if (!is_connected) {
        throw std::runtime_error("messaging adapter is not connected");
    }

    impl_->subscribers[topic].push_back(std::move(callback));
}

} // namespace messaging::v2