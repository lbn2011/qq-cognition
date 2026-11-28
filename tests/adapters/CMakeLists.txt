add_executable(qq_adapter_tests onebot_test.cpp cloud_test.cpp onebot_gateway_test.cpp worker_test.cpp)
target_link_libraries(qq_adapter_tests PRIVATE qq_adapters Catch2::Catch2WithMain)
include(Catch)
catch_discover_tests(qq_adapter_tests PROPERTIES LABELS "runtime;adapters")
