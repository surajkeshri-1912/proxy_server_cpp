cmake_minimum_required(VERSION 3.10)
project(proxy_server_cpp)

# Use C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add include folder
include_directories(include)

# Collect all .cpp files inside src/
file(GLOB SOURCES
    src/*.cpp
)

# Create executable
add_executable(proxy ${SOURCES})

# Link pthread (required for ThreadPool)
find_package(Threads REQUIRED)
target_link_libraries(proxy PRIVATE Threads::Threads)
