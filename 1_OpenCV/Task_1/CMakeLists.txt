set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
cmake_minimum_required(VERSION 3.16)
project(Task1OpenCV LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCV REQUIRED COMPONENTS
    core
    imgproc
    imgcodecs
    highgui
)

add_executable(part1_coin_extraction src/part1_coin_extraction.cpp)
target_link_libraries(part1_coin_extraction PRIVATE ${OpenCV_LIBS})

add_executable(part2_contour_area src/part2_contour_area.cpp)
target_link_libraries(part2_contour_area PRIVATE ${OpenCV_LIBS})

target_include_directories(part1_coin_extraction PRIVATE ${PROJECT_SOURCE_DIR}/include)
target_include_directories(part2_contour_area PRIVATE ${PROJECT_SOURCE_DIR}/include)