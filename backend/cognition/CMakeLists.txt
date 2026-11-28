add_library(qq_cognition src/service.cpp src/participation.cpp src/affect.cpp src/curiosity.cpp src/specialists.cpp src/evolution.cpp)
target_link_libraries(qq_cognition PUBLIC qq_common)
target_include_directories(qq_cognition PUBLIC include)
target_compile_features(qq_cognition PUBLIC cxx_std_20)
