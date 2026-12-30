cmake_minimum_required(VERSION 3.10)

project(next)

file(GLOB ${PROJECT_NAME}_srcFiles CONFIGURE_DEPENDS
    "src/*.cpp"
    "src/core/*.cpp"
    "src/math/*.cpp"
    "src/anim/*.cpp"
    "src/analytics/*.cpp"
    "src/network/*.cpp"
)

file(GLOB ${PROJECT_NAME}_osFiles CONFIGURE_DEPENDS
    "src/os/*.cpp"
)

file(GLOB ${PROJECT_NAME}_osOSXFiles CONFIGURE_DEPENDS
    "src/os/*.mm"
)

set(${PROJECT_NAME}_incPaths
    "inc"
    "inc/core"
    "inc/math"
    "inc/anim"
    "inc/analytics"
    "inc/network"
    "inc/os"
    "../ssl/include"
)

# This path is only needed on the BSDs
if(UNIX AND NOT APPLE AND NOT LINUX)
    set(${PROJECT_NAME}_incPaths
        ${${PROJECT_NAME}_incPaths}
        "/usr/local/include"
    )
endif()

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${${PROJECT_NAME}_srcFiles} ${${PROJECT_NAME}_osFiles})

# Dynamic Library
if(desktop)
    add_library(${PROJECT_NAME}-editor SHARED ${${PROJECT_NAME}_srcFiles} ${${PROJECT_NAME}_osFiles})
    target_compile_definitions(${PROJECT_NAME}-editor PRIVATE SHARED_DEFINE NEXT_LIBRARY)
    target_include_directories(${PROJECT_NAME}-editor PRIVATE ${${PROJECT_NAME}_incPaths})

    # Link OpenSSL: use CMake targets on macOS, plain names elsewhere
    if(APPLE AND OPENSSL_FOUND)
        target_link_libraries(${PROJECT_NAME}-editor PRIVATE OpenSSL::SSL OpenSSL::Crypto)
    else()
        target_link_libraries(${PROJECT_NAME}-editor PRIVATE ssl crypto)
    endif()

    # macOS-specific configurations
    if(APPLE)
        set_source_files_properties(src/os/nativedragdrop.mm PROPERTIES COMPILE_FLAGS "-fblocks")
        set_target_properties(${PROJECT_NAME}-editor PROPERTIES
            MACOSX_RPATH TRUE
            SUFFIX ".dylib"
        )
        target_compile_definitions(${PROJECT_NAME}-editor PRIVATE NEXT_LIBRARY)
        
        # Set RPATH for bundled OpenSSL (only if found)
        if(OPENSSL_FOUND)
            set_target_properties(${PROJECT_NAME}-editor PROPERTIES
                INSTALL_RPATH "@executable_path/../Frameworks"
                BUILD_WITH_INSTALL_RPATH TRUE
            )
        endif()

        enable_language(OBJCXX)
        target_sources(${PROJECT_NAME}-editor PRIVATE ${${PROJECT_NAME}_osOSXFiles})
        target_link_libraries(${PROJECT_NAME}-editor PRIVATE "-framework Foundation" "-framework AppKit" objc)
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        find_package(PkgConfig REQUIRED)
        pkg_check_modules(GTK3 REQUIRED IMPORTED_TARGET gtk+-3.0)
        target_link_libraries(${PROJECT_NAME}-editor PRIVATE PkgConfig::GTK3 X11 Xcursor)
    elseif(WIN32)
        target_link_directories(${PROJECT_NAME}-editor PRIVATE "../ssl/lib")
        target_link_libraries(${PROJECT_NAME}-editor PRIVATE User32 Comctl32 Ole32 Uuid Ws2_32 Crypt32 Advapi32 Shell32)
    endif()

    # Solve build error using Clang on BSDs
    if(UNIX AND NOT APPLE AND NOT LINUX)
        set(THREADS_PREFER_PTHREAD_FLAG TRUE)
        find_package(Threads)
        target_link_libraries(${PROJECT_NAME}-editor PRIVATE ${CMAKE_THREAD_LIBS_INIT})
        target_compile_options(${PROJECT_NAME}-editor PRIVATE -fPIC)
    endif()

    set_target_properties(${PROJECT_NAME}-editor PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "../../${LIB_PATH}"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "../../${LIB_PATH}"
        FOLDER "thirdparty"
    )

    # Install
    install(TARGETS ${PROJECT_NAME}-editor
        LIBRARY DESTINATION ${LIB_PATH}
        ARCHIVE DESTINATION ${LIB_PATH}
        RUNTIME DESTINATION ${LIB_PATH}
    )

    # Install includes
    install(DIRECTORY inc/
        DESTINATION ${INC_PATH}/next
        FILES_MATCHING PATTERN "*.h"
    )
endif()

# Static Library
add_library(${PROJECT_NAME} STATIC ${${PROJECT_NAME}_srcFiles})
target_include_directories(${PROJECT_NAME} PRIVATE ${${PROJECT_NAME}_incPaths})

# Add OS-specific sources only for desktop platforms (matching QBS behavior)
if(desktop)
    target_sources(${PROJECT_NAME} PRIVATE ${${PROJECT_NAME}_osFiles})
    if(APPLE)
        target_sources(${PROJECT_NAME} PRIVATE ${${PROJECT_NAME}_osOSXFiles})
        target_link_libraries(${PROJECT_NAME} PRIVATE "-framework Foundation" "-framework AppKit" objc)
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        target_link_libraries(${PROJECT_NAME} PRIVATE PkgConfig::GTK3 X11 Xcursor)
    elseif(WIN32)
        target_link_libraries(${PROJECT_NAME} PRIVATE User32 Comctl32 Ole32 Uuid Ws2_32 Crypt32 Advapi32 Shell32)
    endif()
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY_DEBUG "../../${STATIC_PATH}"
    ARCHIVE_OUTPUT_DIRECTORY_RELEASE "../../${STATIC_PATH}"
    FOLDER "thirdparty"
)

# Solve build error using Clang on BSDs
if(UNIX AND NOT APPLE AND NOT LINUX)
    target_compile_options(${PROJECT_NAME} PRIVATE -fPIC)
endif()

# Enable position independent code for shared library linking
set_target_properties(${PROJECT_NAME} PROPERTIES POSITION_INDEPENDENT_CODE ON)

# Install
install(TARGETS ${PROJECT_NAME}
    LIBRARY DESTINATION ${STATIC_PATH}
    ARCHIVE DESTINATION ${STATIC_PATH}
)
