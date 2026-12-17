#include "messaging_v2.hpp"

#include <cstdlib>
#include <stdexcept>
#include <string>
#include <vector>

int main() {
    messaging::v2::InMemoryAdapter bus;
    bus.connect("test");

    std::vector<std::string> received;
    bus.consume("orders", [&received](const std::string& payload) {
        received.push_back(payload);
    });

    bus.produce("orders", "created");
    bus.produce("orders", "shipped");

    if (received != std::vector<std::string>{"created", "shipped"}) {
        return EXIT_FAILURE;
    }

    bus.disconnect();

    try {
        bus.produce("orders", "unexpected");
        return EXIT_FAILURE;
    } catch (const std::runtime_error&) {
    }

    return EXIT_SUCCESS;
}