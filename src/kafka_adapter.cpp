#include "messaging_v2.hpp"

#ifdef MESSAGING_V2_HAS_KAFKA

#include <librdkafka/rdkafkacpp.h>

#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>

namespace messaging::v2 {

namespace {

struct MessageTask {
    std::string topic;
    std::string payload;
    std::string key;
};

} // namespace

struct KafkaAdapter::Impl {
    std::unique_ptr<RdKafka::Producer> producer;
    std::unique_ptr<RdKafka::Conf> configuration;
    std::queue<MessageTask> tasks;
    std::mutex mutex;
    std::condition_variable wake;
    std::thread worker;
    std::atomic<bool> stop{false};

    Impl() : configuration(RdKafka::Conf::create(RdKafka::Conf::CONF_GLOBAL)) {}
};

KafkaAdapter::KafkaAdapter() : impl_(std::make_unique<Impl>()) {
    impl_->worker = std::thread(&KafkaAdapter::workerLoop, this);
}

KafkaAdapter::~KafkaAdapter() {
    disconnect();
}

void KafkaAdapter::connect(const std::string& brokers) {
    std::string error;
    if (impl_->configuration->set("metadata.broker.list", brokers, error)
        != RdKafka::Conf::CONF_OK) {
        throw std::runtime_error("Kafka configuration failed: " + error);
    }

    impl_->producer.reset(RdKafka::Producer::create(impl_->configuration.get(), error));
    if (!impl_->producer) {
        throw std::runtime_error("Kafka producer creation failed: " + error);
    }

    is_connected = true;
}

void KafkaAdapter::disconnect() {
    impl_->stop = true;
    impl_->wake.notify_one();

    if (impl_->worker.joinable()) {
        impl_->worker.join();
    }

    if (is_connected && impl_->producer) {
        impl_->producer->flush(5000);
        impl_->producer.reset();
    }

    is_connected = false;
}

void KafkaAdapter::produce(
    const std::string& topic,
    const std::string& payload,
    const std::string& key
) {
    if (!is_connected || !impl_->producer) {
        throw std::runtime_error("Kafka adapter is not connected");
    }

    {
        std::lock_guard<std::mutex> lock(impl_->mutex);
        impl_->tasks.push({topic, payload, key});
    }
    impl_->wake.notify_one();
}

void KafkaAdapter::workerLoop() {
    while (true) {
        MessageTask task;
        {
            std::unique_lock<std::mutex> lock(impl_->mutex);
            impl_->wake.wait(lock, [this] {
                return !impl_->tasks.empty() || impl_->stop;
            });

            if (impl_->stop && impl_->tasks.empty()) {
                break;
            }

            task = std::move(impl_->tasks.front());
            impl_->tasks.pop();
        }

        if (!is_connected || !impl_->producer) {
            continue;
        }

        impl_->producer->produce(
            task.topic,
            RdKafka::Topic::PARTITION_UA,
            RdKafka::Producer::RK_MSG_COPY,
            const_cast<char*>(task.payload.data()),
            task.payload.size(),
            task.key.empty() ? nullptr : task.key.data(),
            task.key.size(),
            0,
            nullptr,
            nullptr
        );
        impl_->producer->poll(0);
    }
}

void KafkaAdapter::consume(const std::string& topic, MessageCallback callback) {
    (void)topic;
    (void)callback;
    throw std::logic_error("Kafka consumption is not implemented in this experimental adapter");
}

} // namespace messaging::v2

#endif