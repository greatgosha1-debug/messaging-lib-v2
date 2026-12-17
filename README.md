# messaging-lib-v2

A small C++17 messaging abstraction with a dependency-free in-memory transport and opt-in experimental adapters for Kafka and NATS.

The default build performs no network access and requires no broker. It is intended to demonstrate a clean adapter boundary, callback-based consumption, and a runnable local example.

## Prerequisites

For the default library, example, and test:

- CMake 3.15 or newer
- A C++17 compiler

Optional adapters require Conan 2 and their respective client libraries:

- Kafka: librdkafka
- NATS: cnats

## Quick start

    cmake -S . -B build
    cmake --build build --config Release
    cd build
    ctest -C Release --output-on-failure
    cd ..

Run the example on Windows with a Visual Studio generator:

    .\build\examples\Release\messaging_v2_example.exe

On a single-configuration generator:

    ./build/examples/messaging_v2_example

Expected output:

    received: hello from messaging-lib-v2

## API sketch

    messaging::v2::InMemoryAdapter bus;
    bus.connect("example");
    bus.consume("events", [](const std::string& payload) {
        // Handle the message.
    });
    bus.produce("events", "hello");
    bus.disconnect();

## CMake options

- ENABLE_KAFKA: builds the experimental Kafka adapter; default OFF
- ENABLE_NATS: builds the experimental NATS adapter; default OFF
- MESSAGING_V2_BUILD_EXAMPLES: builds the runnable example; default ON
- BUILD_TESTING: builds and registers the in-memory test; default ON through CTest

## Verification scope

The in-memory transport, example, test, and install rules are designed to build without external packages. The Kafka and NATS adapters are disabled by default and remain experimental until their Conan dependency matrix and live-broker behavior are verified.
