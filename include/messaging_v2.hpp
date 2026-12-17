#pragma once

#include <functional>
#include <memory>
#include <string>

namespace messaging::v2 {

using MessageCallback = std::function<void(const std::string&)>;

class IMessaging {
public:
    virtual ~IMessaging() = default;

    virtual void connect(const std::string& connection) = 0;
    virtual void disconnect() = 0;
    virtual void produce(
        const std::string& topic,
        const std::string& payload,
        const std::string& key = ""
    ) = 0;
    virtual void consume(const std::string& topic, MessageCallback callback) = 0;

protected:
    bool is_connected = false;
};

class InMemoryAdapter final : public IMessaging {
public:
    InMemoryAdapter();
    ~InMemoryAdapter() override;

    InMemoryAdapter(const InMemoryAdapter&) = delete;
    InMemoryAdapter& operator=(const InMemoryAdapter&) = delete;

    void connect(const std::string& connection) override;
    void disconnect() override;
    void produce(
        const std::string& topic,
        const std::string& payload,
        const std::string& key = ""
    ) override;
    void consume(const std::string& topic, MessageCallback callback) override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

#ifdef MESSAGING_V2_HAS_KAFKA
class KafkaAdapter final : public IMessaging {
public:
    KafkaAdapter();
    ~KafkaAdapter() override;

    void connect(const std::string& brokers) override;
    void disconnect() override;
    void produce(
        const std::string& topic,
        const std::string& payload,
        const std::string& key = ""
    ) override;
    void consume(const std::string& topic, MessageCallback callback) override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;

    void workerLoop();
};
#endif

#ifdef MESSAGING_V2_HAS_NATS
class NatsAdapter final : public IMessaging {
public:
    NatsAdapter();
    ~NatsAdapter() override;

    void connect(const std::string& url) override;
    void disconnect() override;
    void produce(
        const std::string& topic,
        const std::string& payload,
        const std::string& key = ""
    ) override;
    void consume(const std::string& topic, MessageCallback callback) override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
#endif

} // namespace messaging::v2