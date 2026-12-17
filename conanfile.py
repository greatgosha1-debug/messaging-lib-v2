from conan import ConanFile
from conan.tools.cmake import CMake, cmake_layout


class MessagingLibV2(ConanFile):
    name = "messaging-lib-v2"
    version = "0.1.0"

    settings = "os", "compiler", "build_type", "arch"
    options = {
        "shared": [True, False],
        "fPIC": [True, False],
        "with_kafka": [True, False],
        "with_nats": [True, False],
    }
    default_options = {
        "shared": False,
        "fPIC": True,
        "with_kafka": False,
        "with_nats": False,
    }

    generators = "CMakeDeps", "CMakeToolchain"
    exports_sources = "CMakeLists.txt", "src/*", "include/*", "examples/*", "tests/*"

    def requirements(self):
        if self.options.with_kafka:
            self.requires("librdkafka/2.3.0")
        if self.options.with_nats:
            self.requires("cnats/3.8.0")

    def config_options(self):
        if self.settings.os == "Windows":
            del self.options.fPIC

    def layout(self):
        cmake_layout(self)

    def build(self):
        cmake = CMake(self)
        cmake.configure(variables={
            "ENABLE_KAFKA": "ON" if self.options.with_kafka else "OFF",
            "ENABLE_NATS": "ON" if self.options.with_nats else "OFF",
        })
        cmake.build()

    def package(self):
        cmake = CMake(self)
        cmake.install()

    def package_info(self):
        self.cpp_info.libs = ["messaging_lib_v2"]
        self.cpp_info.set_property(
            "cmake_target_name",
            "messaging-lib-v2::messaging_lib_v2",
        )