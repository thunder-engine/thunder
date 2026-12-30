cmake_minimum_required(VERSION 3.10)

if (desktop)

project(buildtools)

file(GLOB ${PROJECT_NAME}_srcFiles
    "*.cpp"
    "converter/*.cpp"
	"generated/*.cpp"
    "*.qrc"
    "*.h" 
)

set(${PROJECT_NAME}_incPaths
    "../../../"
    "../../../engine/includes"
    "../../../engine/includes/resources"
    "../../../engine/includes/components"
    "../../../editor/includes"
    "../../../thirdparty/next/inc"
    "../../../thirdparty/next/inc/math"
    "../../../thirdparty/next/inc/core"
    "../../../thirdparty/zlib/src"
    "../../../thirdparty/minizip"
    "../../../thirdparty/ssl/include"
)

# This path is only needed on the BSDs
if(UNIX AND NOT APPLE AND NOT LINUX)
    set(${PROJECT_NAME}_incPaths
        ${${PROJECT_NAME}_incPaths}
        "/usr/local/include"
    )
endif()

add_library(${PROJECT_NAME} SHARED ${${PROJECT_NAME}_srcFiles})

target_link_libraries(${PROJECT_NAME} PRIVATE
    next-editor
    engine-editor
    minizip
    editor
)

# Link OpenSSL: use CMake targets on macOS, plain names elsewhere
if(APPLE AND OPENSSL_FOUND)
    target_link_libraries(${PROJECT_NAME} PRIVATE OpenSSL::SSL OpenSSL::Crypto)
else()
    target_link_libraries(${PROJECT_NAME} PRIVATE ssl crypto)
endif()

if(APPLE)
    # Set RPATH for bundled OpenSSL (only if found)
    if(OPENSSL_FOUND)
        set_target_properties(${PROJECT_NAME} PROPERTIES
            INSTALL_RPATH "@executable_path/../Frameworks"
            BUILD_WITH_INSTALL_RPATH TRUE
        )
    endif()
elseif(WIN32)
    target_link_directories(${PROJECT_NAME} PRIVATE "../../../thirdparty/ssl/lib")
    target_link_libraries(${PROJECT_NAME} PRIVATE
        Ws2_32
        Crypt32
        Advapi32
        User32
        Gdi32
    )
endif()

target_compile_definitions(${PROJECT_NAME} PRIVATE
    SHARED_DEFINE
)

target_include_directories(${PROJECT_NAME} PRIVATE ${${PROJECT_NAME}_incPaths} ${CMAKE_CURRENT_BINARY_DIR})

set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "../../../${PLUGINS_PATH}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "../../../${PLUGINS_PATH}"
    FOLDER "modules/editor"
)

install(TARGETS ${PROJECT_NAME}
	DESTINATION "${PLUGINS_PATH}"
)

if (desktop AND UNIX AND NOT APPLE)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        INSTALL_RPATH "$ORIGIN/../../lib"
    )

    # Solve build error using Clang on BSDs
    if (NOT LINUX)
        target_compile_options(${PROJECT_NAME} PRIVATE -fPIC)
    endif()
endif()

if (APPLE)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        INSTALL_NAME_DIR "@executable_path"
    )
endif()

endif()
