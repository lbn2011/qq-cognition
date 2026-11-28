add_library(qq_memory src/repositories.cpp)
target_include_directories(qq_memory PUBLIC include)
target_link_libraries(qq_memory PUBLIC qq_common mongo::mongocxx_shared mongo::bsoncxx_shared OpenSSL::Crypto)
target_link_libraries(qq_memory PRIVATE qq_warnings)
