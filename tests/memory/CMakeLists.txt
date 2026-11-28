add_executable(qq_memory_tests repository_test.cpp)
target_link_libraries(qq_memory_tests PRIVATE qq_memory Catch2::Catch2WithMain)
include(Catch)
catch_discover_tests(qq_memory_tests PROPERTIES LABELS memory)
