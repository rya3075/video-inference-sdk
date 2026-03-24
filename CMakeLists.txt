cmake_minimum_required(VERSION 3.10)
project(VideoInferenceSDK)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O2")

find_package(PkgConfig REQUIRED)

pkg_check_modules(GSTREAMER REQUIRED
    gstreamer-1.0
    gstreamer-app-1.0
)

include_directories(
    ${GSTREAMER_INCLUDE_DIRS}
    /opt/nvidia/deepstream/deepstream/sources/includes
)

link_directories(
    ${GSTREAMER_LIBRARY_DIRS}
    /opt/nvidia/deepstream/deepstream/lib
)

add_library(video_sdk
    sdk.cpp
)

add_executable(demo main.cpp)

target_link_libraries(video_sdk
    ${GSTREAMER_LIBRARIES}
    nvdsgst_meta
    nvds_meta
)

target_link_libraries(demo
    video_sdk
)