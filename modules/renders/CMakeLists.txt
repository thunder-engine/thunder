cmake_minimum_required(VERSION 3.10)

project(renders)

# Vulkan is not supported on macOS (matching QBS behavior)
if(NOT APPLE)
    add_subdirectory(rendervk)
endif()

add_subdirectory(rendergl)
add_subdirectory(rendermt)
