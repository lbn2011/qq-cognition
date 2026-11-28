add_executable(qq_runtime_tests event_scene_test.cpp)
target_link_libraries(qq_runtime_tests PRIVATE qq_core Catch2::Catch2WithMain)
include(Catch)
catch_discover_tests(qq_runtime_tests PROPERTIES LABELS runtime)
