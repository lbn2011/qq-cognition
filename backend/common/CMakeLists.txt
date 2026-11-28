add_library(qq_common src/wire.cpp src/validation.cpp)
target_link_libraries(qq_common PUBLIC nlohmann_json::nlohmann_json Boost::asio Boost::beast Boost::uuid qq_warnings)
target_include_directories(qq_common PUBLIC include)
target_compile_features(qq_common PUBLIC cxx_std_20)
