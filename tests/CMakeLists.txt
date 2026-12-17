add_executable(messaging_v2_test in_memory_test.cpp)
target_link_libraries(messaging_v2_test PRIVATE messaging-lib-v2::messaging_lib_v2)

add_test(NAME messaging_v2_test COMMAND messaging_v2_test)