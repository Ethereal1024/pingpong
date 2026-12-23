cmake_minimum_required(VERSION 3.16)
project(main LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# OpenCV
find_package(OpenCV REQUIRED)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory(src/iris)
add_subdirectory(src/vertebra)
add_subdirectory(src/pp_detector)
add_subdirectory(src/img2cam)
add_subdirectory(src/table_locate)

add_executable(${PROJECT_NAME}
    main.cpp
    # calibrate.cpp
)

# add_executable(calib calib_capture.cpp)

target_link_libraries(${PROJECT_NAME} PRIVATE
    iris
    pp_detector
    vertebra
    img2cam
    table_locate
)


# target_link_libraries(calib PRIVATE
#     iris
# )
