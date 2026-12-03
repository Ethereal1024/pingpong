cmake_minimum_required(VERSION 3.16)
project(main LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# OpenCV
find_package(OpenCV REQUIRED)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory(qianli_vision)

add_executable(${PROJECT_NAME}
    main.cpp
    pp_detector/pp_detector.cpp
    calibrate.cpp
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    qianli_vision
)