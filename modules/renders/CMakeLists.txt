cmake_minimum_required(VERSION 3.10)

project(renders)

if(APPLE)
    # macOS and other Apple platforms use the Metal renderer.
    add_subdirectory(rendermt)
else()
    add_subdirectory(rendergl)

    # Vulkan is not supported on Apple platforms.
    add_subdirectory(rendervk)
endif()
