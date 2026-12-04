cmake_minimum_required(VERSION 3.28)
project(point_stats  LANGUAGES CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
#三个静态库
add_library(core_lib STATIC
    modules/core/src/point.cpp
    modules/core/src/vec_math.cpp
    )
target_include_directories(core_lib PUBLIC
    modules/core/include
    )
add_library(stats_lib STATIC
    modules/stats/src/summary.cpp
    modules/stats/src/bounding_box.cpp)
target_include_directories(stats_lib PUBLIC
    modules/stats/include
    )
target_link_libraries(stats_lib PRIVATE core_lib)
add_library(io_lib STATIC
    modules/io/src/loader.cpp
    modules/io/src/printer.cpp
    )
target_include_directories(io_lib PUBLIC
    modules/io/include
    )
target_link_libraries(io_lib PRIVATE core_lib)
    #程序一：analyzer
add_executable(analyzer
    apps/analyzer/main.cpp)
target_link_libraries(analyzer PRIVATE stats_lib io_lib)
#程序二：validator
add_executable(validator
    apps/validator/main.cpp)
target_link_libraries(validator PRIVATE io_lib)
