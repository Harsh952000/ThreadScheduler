cmake_minimum_required(VERSION 3.16)
project(ThreadScheduler VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-Wall -Wextra -Wpedantic
    $<$<CONFIG:Debug>:-g -fsanitize=address,undefined>
    $<$<CONFIG:Release>:-O2>)
add_link_options($<$<CONFIG:Debug>:-fsanitize=address,undefined>)

include_directories(include)

add_executable(scheduler
    src/main.cpp
    src/thread.cpp
    src/mutex.cpp
    src/scheduler.cpp
)
target_link_libraries(scheduler pthread)
