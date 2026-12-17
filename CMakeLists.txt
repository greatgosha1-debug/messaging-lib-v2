cmake_minimum_required(VERSION 3.15)
project(messaging-lib-v2 LANGUAGES CXX)

include(GNUInstallDirs)
include(CTest)

option(ENABLE_KAFKA "Build the experimental Kafka adapter" OFF)
option(ENABLE_NATS "Build the experimental NATS adapter" OFF)
option(MESSAGING_V2_BUILD_EXAMPLES "Build the in-memory example" ON)

set(MESSAGING_SOURCES src/messaging.cpp)

if(ENABLE_KAFKA)
    find_package(Threads REQUIRED)
    find_package(RdKafka CONFIG QUIET)
    if(NOT RdKafka_FOUND)
        find_package(PkgConfig REQUIRED)
        pkg_check_modules(KAFKA REQUIRED IMPORTED_TARGET rdkafka++)
    endif()
    list(APPEND MESSAGING_SOURCES src/kafka_adapter.cpp)
endif()

if(ENABLE_NATS)
    find_package(cnats CONFIG REQUIRED)
    list(APPEND MESSAGING_SOURCES src/nats_adapter.cpp)
endif()

add_library(messaging_lib_v2 STATIC ${MESSAGING_SOURCES})
add_library(messaging-lib-v2::messaging_lib_v2 ALIAS messaging_lib_v2)

target_compile_features(messaging_lib_v2 PUBLIC cxx_std_17)
set_target_properties(messaging_lib_v2 PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_include_directories(messaging_lib_v2 PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

if(ENABLE_KAFKA)
    target_compile_definitions(messaging_lib_v2 PUBLIC MESSAGING_V2_HAS_KAFKA=1)
    target_link_libraries(messaging_lib_v2 PRIVATE Threads::Threads)
    if(RdKafka_FOUND)
        target_link_libraries(messaging_lib_v2 PRIVATE RdKafka::rdkafka++)
    else()
        target_link_libraries(messaging_lib_v2 PRIVATE PkgConfig::KAFKA)
    endif()
endif()

if(ENABLE_NATS)
    target_compile_definitions(messaging_lib_v2 PUBLIC MESSAGING_V2_HAS_NATS=1)
    target_link_libraries(messaging_lib_v2 PRIVATE cnats::nats_static)
endif()

if(MESSAGING_V2_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

install(TARGETS messaging_lib_v2
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})