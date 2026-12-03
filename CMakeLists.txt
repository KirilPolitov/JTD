cmake_minimum_required(VERSION 4.4)
project(JTD)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_BUILD_RPATH "\$ORIGIN/lib")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3")

include_directories("/home/kp/Documents/SFML-3.1.0/include")
link_directories("/home/kp/Documents/SFML-3.1.0/lib")

add_executable(JTD main.cpp)
target_link_libraries(JTD PRIVATE sfml-graphics sfml-window sfml-audio sfml-system)