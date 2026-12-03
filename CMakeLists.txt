cmake_minimum_required(VERSION 3.21)
project(bench LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCV 5.0.0 EXACT REQUIRED
             PATHS /opt/opencv NO_DEFAULT_PATH)

# dlib via tarball (no git needed in the image)
include(FetchContent)
FetchContent_Declare(dlib
    URL https://github.com/davisking/dlib/archive/refs/tags/v19.24.6.tar.gz)
set(DLIB_NO_GUI_SUPPORT ON CACHE BOOL "" FORCE)
set(DLIB_USE_CUDA OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(dlib)

# Renamed: the library must not share its name with the bench executable
add_library(handsign_core STATIC
    src/lib/hand_keypoint_detection.cpp
    src/lib/hand_sign_classification.cpp
    src/lib/get_data.cpp
    src/lib/models.cpp)
target_include_directories(handsign_core PUBLIC src/lib)
# PUBLIC because get_data.h exposes dlib types
target_link_libraries(handsign_core PUBLIC dlib::dlib ${OpenCV_LIBS})

include(cmake/download_model.cmake)

add_executable(collector src/collector.cpp)
target_link_libraries(collector PRIVATE handsign_core)
target_link_options(collector PRIVATE -Wl,--gc-sections)

add_executable(bench src/bench.cpp)   # add your dlib_mlp / dlib_svm / norm files here
target_link_libraries(bench PRIVATE handsign_core)

add_executable(main src/main.cpp)   # add your dlib_mlp / dlib_svm / norm files here
target_link_libraries(main PRIVATE handsign_core)
