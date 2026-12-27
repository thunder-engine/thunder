cmake_minimum_required(VERSION 3.10)

project(media)

file(GLOB ${PROJECT_NAME}_srcFiles
    "src/*.cpp"
    "src/components/*.cpp"
    "src/resources/*.cpp"
    "../../thirdparty/libogg/src/*.c"
    "../../thirdparty/libvorbis/src/mapping0.c"
    "../../thirdparty/libvorbis/src/lsp.c"
    "../../thirdparty/libvorbis/src/lpc.c"
    "../../thirdparty/libvorbis/src/lookup.c"
    "../../thirdparty/libvorbis/src/info.c"
    "../../thirdparty/libvorbis/src/floor1.c"
    "../../thirdparty/libvorbis/src/floor0.c"
    "../../thirdparty/libvorbis/src/envelope.c"
    "../../thirdparty/libvorbis/src/codebook.c"
    "../../thirdparty/libvorbis/src/block.c"
    "../../thirdparty/libvorbis/src/bitrate.c"
    "../../thirdparty/libvorbis/src/analysis.c"
    "../../thirdparty/libvorbis/src/window.c"
    "../../thirdparty/libvorbis/src/vorbisenc.c"
    "../../thirdparty/libvorbis/src/synthesis.c"
    "../../thirdparty/libvorbis/src/smallft.c"
    "../../thirdparty/libvorbis/src/sharedbook.c"
    "../../thirdparty/libvorbis/src/res0.c"
    "../../thirdparty/libvorbis/src/registry.c"
    "../../thirdparty/libvorbis/src/psy.c"
    "../../thirdparty/libvorbis/src/mdct.c"
    "../../thirdparty/libvorbis/src/vorbisfile.c"
)

set(${PROJECT_NAME}_incPaths
    "includes"
    "../../common"
    "../../engine/includes"
    "../../engine/includes/resources"
    "../../engine/includes/components"
    "../../editor/includes"
    "../../thirdparty/next/inc"
    "../../thirdparty/next/inc/math"
    "../../thirdparty/next/inc/core"
    "../../thirdparty/next/inc/os"
    "../../thirdparty/openal/include"
    "../../thirdparty/libogg/src"
    "../../thirdparty/libvorbis/src"
    "../../thirdparty/miniaudio"
)

# OpenAL configuration
if(UNIX AND NOT APPLE)
    # For Android, use the OpenAL from thirdparty
    if(ANDROID)
        set(${PROJECT_NAME}_incPaths
            ${${PROJECT_NAME}_incPaths}
            "../../thirdparty/openal/include"
        )
    else()
        # For other Unix systems, try to find system OpenAL first
        find_package(OpenAL QUIET)
        if(OpenAL_FOUND)
            set(${PROJECT_NAME}_incPaths
                ${${PROJECT_NAME}_incPaths}
                ${OPENAL_INCLUDE_DIR}
            )
        else()
            # Fallback to thirdparty OpenAL
            set(${PROJECT_NAME}_incPaths
                ${${PROJECT_NAME}_incPaths}
                "../../thirdparty/openal/include"
            )
        endif()

        # This path is only needed on the BSDs
        if(NOT LINUX)
            set(${PROJECT_NAME}_incPaths
                ${${PROJECT_NAME}_incPaths}
                "/usr/local/include"
            )
        endif()
    endif()
endif()

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/../.. FILES ${${PROJECT_NAME}_srcFiles})

# Dynamic Library
if(desktop)
    add_library(${PROJECT_NAME}-editor SHARED
        ${${PROJECT_NAME}_srcFiles}
        "src/converters/audioconverter.cpp"
    )

    if(WIN32)
        target_link_libraries(${PROJECT_NAME}-editor PRIVATE 
            ${CMAKE_CURRENT_SOURCE_DIR}/../../thirdparty/openal/windows/x64/OpenAL32.lib
        )
    endif()

    target_link_libraries(${PROJECT_NAME}-editor PRIVATE
        next-editor
        engine-editor
        editor
    )
    target_compile_definitions(${PROJECT_NAME}-editor PRIVATE
        SHARED_DEFINE
        MEDIA_LIBRARY
    )

    if(UNIX AND NOT APPLE)
        target_link_libraries(${PROJECT_NAME}-editor PRIVATE ${OPENAL_LIBRARY})
        set_target_properties(${PROJECT_NAME}-editor PROPERTIES
            INSTALL_RPATH "$ORIGIN/../../lib"
        )

        # Solve build error using Clang on BSDs
        if(NOT LINUX)
            target_compile_options(${PROJECT_NAME}-editor PRIVATE -fPIC)
        endif()
    endif()

    target_include_directories(${PROJECT_NAME}-editor PRIVATE ${${PROJECT_NAME}_incPaths} ${CMAKE_CURRENT_BINARY_DIR})

    set_target_properties(${PROJECT_NAME}-editor PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "../../${PLUGINS_PATH}"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "../../${PLUGINS_PATH}"
        FOLDER "modules"
    )

    install(TARGETS ${PROJECT_NAME}-editor
            DESTINATION "${PLUGINS_PATH}"
    )

    install(FILES "includes/${PROJECT_NAME}.h"
            DESTINATION "${INC_PATH}/modules"
    )

    install(FILES "includes/components/audiosource.h"
            DESTINATION "${INC_PATH}/engine"
    )
    
    install(FILES "includes/resources/audioclip.h"
            DESTINATION "${INC_PATH}/engine"
    )

    if(WIN32)
        install(FILES "../../thirdparty/openal/windows/bin/OpenAL32.dll" DESTINATION "${BIN_PATH}")
    endif()
endif()

# Static Library
add_library(${PROJECT_NAME} STATIC ${${PROJECT_NAME}_srcFiles})
target_link_libraries(${PROJECT_NAME} PRIVATE
    next
    engine
)

if(NOT desktop)
    target_compile_definitions(${PROJECT_NAME} PRIVATE
        THUNDER_MOBILE
    )
endif()

if(UNIX AND NOT APPLE)
    if(ANDROID)
        # For Android, OpenAL is provided by the system - no explicit linking needed
        # (matching QBS behavior where Android doesn't link OpenAL explicitly)
    elseif(OpenAL_FOUND)
        # For other Unix systems with system OpenAL
        target_link_libraries(${PROJECT_NAME} PRIVATE ${OPENAL_LIBRARY})
    else()
        # Fallback to thirdparty OpenAL for other Unix systems
        target_link_libraries(${PROJECT_NAME} PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/../../thirdparty/openal/unix/libopenal.a
        )
    endif()

    # Solve build error using Clang on BSDs
    if(NOT LINUX)
        target_compile_options(${PROJECT_NAME} PRIVATE -fPIC)
    endif()
endif()

target_include_directories(${PROJECT_NAME} PRIVATE ${${PROJECT_NAME}_incPaths})

set_target_properties(${PROJECT_NAME} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY_DEBUG "../../${STATIC_PATH}"
    ARCHIVE_OUTPUT_DIRECTORY_RELEASE "../../${STATIC_PATH}"
    FOLDER "modules"
)

install(TARGETS ${PROJECT_NAME}
    DESTINATION "${STATIC_PATH}"
)
