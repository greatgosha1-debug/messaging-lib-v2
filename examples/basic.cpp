#include "messaging_v2.hpp"

#include <iostream>
#include <string>

int main() {
    messaging::v2::InMemoryAdapter bus;
    bus.connect("example");

    bus.consume("events", [](const std::string& payload) {
        std::cout << "received: " << payload << '\n';
    });

    bus.produce("events", "hello from messaging-lib-v2");
    bus.disconnect();
}