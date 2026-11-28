add_library(qq_adapters src/onebot.cpp src/net.cpp src/cloud.cpp src/onebot_gateway.cpp src/worker.cpp)
target_include_directories(qq_adapters PUBLIC include)
target_link_libraries(qq_adapters PUBLIC qq_core OpenSSL::SSL)
