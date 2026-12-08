cmake_minimum_required(VERSION 3.16)
project(main LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# OpenCV
find_package(OpenCV REQUIRED)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory(iris)

add_executable(${PROJECT_NAME}
    main.cpp
    pp_detector/pp_detector.cpp
    # calibrate.cpp
)

add_executable(calib calib_capture.cpp)

target_link_libraries(${PROJECT_NAME} PRIVATE
    iris
)


target_link_libraries(calib PRIVATE
    iris
)
