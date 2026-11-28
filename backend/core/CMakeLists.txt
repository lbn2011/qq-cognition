add_library(qq_core src/identity.cpp src/scheduler.cpp src/delivery.cpp src/runtime.cpp)
target_include_directories(qq_core PUBLIC include)
target_link_libraries(qq_core PUBLIC qq_common OpenSSL::Crypto)
