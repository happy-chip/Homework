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

add_executable(part1_sign_detection src/part1_sign_detection.cpp)
target_link_libraries(part1_sign_detection PRIVATE ${OpenCV_LIBS})

target_include_directories(part1_sign_detection PRIVATE ${PROJECT_SOURCE_DIR}/include)

