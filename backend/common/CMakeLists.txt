add_library(qq_common src/wire.cpp)
target_include_directories(qq_common PUBLIC include)
target_compile_features(qq_common PUBLIC cxx_std_20)
target_compile_options(qq_common PRIVATE -Wall -Wextra -Wpedantic -Werror)
