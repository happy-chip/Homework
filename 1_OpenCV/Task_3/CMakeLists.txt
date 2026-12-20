cmake_minimum_required(VERSION 3.16)
project(Task3ArmorDetector LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

find_package(OpenCV REQUIRED COMPONENTS
    core
    imgproc
    imgcodecs
    highgui
    videoio
)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# 动态库
add_library(armor_detector_impl SHARED
    src/armor_detector_impl.cpp
)
target_link_libraries(armor_detector_impl PRIVATE ${OpenCV_LIBS})

#  调试
add_executable(armor_detector
    src/armor_detector.cpp
)
target_link_libraries(armor_detector PRIVATE
    ${OpenCV_LIBS}
    armor_detector_impl
)
#相机
#add_subdirectory(./third_party/hik_camera)
#target_link_libraries(armor_detector PRIVATE hik_camera::hik_camera)
