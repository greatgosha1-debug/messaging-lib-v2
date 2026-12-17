#include "messaging_v2.hpp"

#ifdef MESSAGING_V2_HAS_NATS

#include <nats/nats.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace messaging::v2 {

struct NatsAdapter::Impl {
    natsConnection* connection = nullptr;
    natsOptions* options = nullptr;
    std::vector<natsSubscription*> subscriptions;
    std::vector<std::unique_ptr<MessageCallback>> callbacks;

    Impl() {
        if (natsOptions_Create(&options) != NATS_OK) {
            throw std::runtime_error("NATS option creation failed");
        }
    }

    ~Impl() {
        for (auto* subscription : subscriptions) {
            natsSubscription_Destroy(subscription);
        }
        if (connection) {
            natsConnection_Destroy(connection);
        }
        if (options) {
            natsOptions_Destroy(options);
        }
    }
};

namespace {

void onMessage(natsConnection*, natsSubscription*, natsMsg* message, void* closure) {
    auto* callback = static_cast<MessageCallback*>(closure);
    const std::string payload(natsMsg_GetData(message), natsMsg_GetDataLength(message));
    (*callback)(payload);
    natsMsg_Destroy(message);
}

} // namespace

NatsAdapter::NatsAdapter() : impl_(std::make_unique<Impl>()) {}

NatsAdapter::~NatsAdapter() {
    disconnect();
}

void NatsAdapter::connect(const std::string& url) {
    if (natsOptions_SetURL(impl_->options, url.c_str()) != NATS_OK) {
        throw std::runtime_error("NATS connection address is invalid");
    }

    if (natsConnection_Connect(&impl_->connection, impl_->options) != NATS_OK) {
        throw std::runtime_error("NATS connection failed");
    }

    is_connected = true;
}

void NatsAdapter::disconnect() {
    if (is_connected && impl_->connection) {
        natsConnection_Flush(impl_->connection);
        natsConnection_Close(impl_->connection);
    }
    is_connected = false;
}

void NatsAdapter::produce(
    const std::string& topic,
    const std::string& payload,
    const std::string& key
) {
    (void)key;
    if (!is_connected || !impl_->connection) {
        throw std::runtime_error("NATS adapter is not connected");
    }

    if (natsConnection_Publish(
            impl_->connection,
            topic.c_str(),
            payload.data(),
            static_cast<int>(payload.size())
        ) != NATS_OK) {
        throw std::runtime_error("NATS publish failed");
    }
}

void NatsAdapter::consume(const std::string& topic, MessageCallback callback) {
    if (!is_connected || !impl_->connection) {
        throw std::runtime_error("NATS adapter is not connected");
    }
    if (!callback) {
        throw std::invalid_argument("message callback must not be empty");
    }

    auto storedCallback = std::make_unique<MessageCallback>(std::move(callback));
    natsSubscription* subscription = nullptr;
    if (natsConnection_Subscribe(
            &subscription,
            impl_->connection,
            topic.c_str(),
            onMessage,
            storedCallback.get()
        ) != NATS_OK) {
        throw std::runtime_error("NATS subscription failed");
    }

    impl_->subscriptions.push_back(subscription);
    impl_->callbacks.push_back(std::move(storedCallback));
}

} // namespace messaging::v2

#endif