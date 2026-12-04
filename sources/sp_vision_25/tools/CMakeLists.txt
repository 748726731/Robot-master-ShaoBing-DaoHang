cmake_minimum_required(VERSION 3.16)

add_library(tools OBJECT 
    exiter.cpp
    extended_kalman_filter.cpp
    ransac_sine_fitter.cpp
    img_tools.cpp
    math_tools.cpp
    plotter.cpp
    trajectory.cpp
    recorder.cpp
    logger.cpp
    pid.cpp
    crc.cpp
)

# recorder 等使用 std::thread，Ubuntu 20.04 链接时必须显式带 pthread
find_package(Threads REQUIRED)
target_link_libraries(tools PUBLIC Threads::Threads)