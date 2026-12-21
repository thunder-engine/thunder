cmake_minimum_required(VERSION 3.10)

project(editor)

set(${PROJECT_NAME}_incPaths
    "../"
    "includes"
    "includes/editor"
    "../engine/includes"
    "../engine/includes/components"
    "../engine/includes/resources"
    "../modules/uikit/includes"
    "../modules/uikit/includes/components"
    "../modules/uikit/includes/resources"
    "../thirdparty/next/inc"
    "../thirdparty/next/inc/math"
    "../thirdparty/next/inc/core"
    "../thirdparty/next/inc/anim"
    "../thirdparty/next/inc/os"
    "../thirdparty/assimp/include"
    "../thirdparty/pugixml/src"
    "../thirdparty/glsl"
    "../thirdparty/spirvcross/src"
)

add_definitions (
    -DCOMPANY_NAME="${COMPANY_NAME}"
    -DEDITOR_NAME="${EDITOR_NAME}"
    -DSDK_VERSION="${SDK_VERSION}"
)

if(desktop)
    # This path is only needed on the BSDs
    if(UNIX AND NOT APPLE AND NOT LINUX)
        set(${PROJECT_NAME}_incPaths
            ${${PROJECT_NAME}_incPaths}
            ${Qt5Gui_INCLUDE_DIRS}
            ${Qt5Svg_INCLUDE_DIRS}
            ${Qt5Widgets_INCLUDE_DIRS}
            "/usr/local/include"
        )
    endif()

    set(${PROJECT_NAME}_incPaths
        ${${PROJECT_NAME}_incPaths}
        "includes/editor"
        "../thirdparty/pugixml/src"
        "../thirdparty/assimp/include"
    )

    file(GLOB MOC_HEADERS
        "includes/viewport/*.h"
    )

    file(GLOB EDITOR_SOURCES
        "src/coverters/*.cpp"
        "src/editor/*.cpp"
        "src/*.cpp"
        "generated/*.cpp"
    )

    QT_WRAP_CPP(MOC_SRCS
        "includes/editor/legacyasseteditor.h"
        "includes/editor/assetmanager.h"
        "includes/editor/baseassetprovider.h"
        "includes/editor/legacyeditorgadget.h"
        "includes/editor/editorplatform.h"
        "includes/editor/legacypropertyedit.h"
        "src/legacydocumentmodel.h"
        ${MOC_HEADERS}
    )

    # Dynamic Library
    add_library(${PROJECT_NAME} SHARED ${MOC_SRCS} ${EDITOR_SOURCES})

    target_link_libraries(${PROJECT_NAME} PRIVATE
        assimp
        next-editor
        engine-editor
        uikit-editor
        zlib-editor
        glsl
        spirvcross
        Qt::Core
        Qt::Gui
        Qt::Widgets
        Qt::Svg
    )

    target_compile_definitions(${PROJECT_NAME} PRIVATE
        SHARED_DEFINE
        EDITOR_LIBRARY
    )

    if(UNIX AND NOT APPLE)
        set_target_properties(${PROJECT_NAME} PROPERTIES
            INSTALL_RPATH "$ORIGIN/../lib"
        )

        # Solve build error using Clang on BSDs
        if(NOT LINUX)
            target_compile_options(${PROJECT_NAME} PRIVATE -fPIC)
        endif()
    endif()

    target_include_directories(${PROJECT_NAME} PRIVATE ${${PROJECT_NAME}_incPaths} ${CMAKE_CURRENT_BINARY_DIR})

    file(GLOB ${PROJECT_NAME}_editorFiles
        "src/editor/*.cpp"
        "src/converters/*.cpp"
        "src/converters/shaderbuilder/*.cpp"
        "src/viewport/*.cpp"
    )

    target_sources(${PROJECT_NAME} PRIVATE
        ${${PROJECT_NAME}_editorFiles}
    )

    if(APPLE)
        file(GLOB ${PROJECT_NAME}_objectiveC_sources
            "src/*.m"
        )
        target_sources(${PROJECT_NAME} PRIVATE
            ${${PROJECT_NAME}_objectiveC_sources}
        )
    endif()

    if(WIN32)
        target_link_libraries(${PROJECT_NAME} PRIVATE Shell32)
    elseif(APPLE)
        target_link_libraries(${PROJECT_NAME} PRIVATE "-framework IOKit")
    endif()

    set_target_properties(${PROJECT_NAME} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "../${LIB_PATH}"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "../${LIB_PATH}"
    )

    install(TARGETS ${PROJECT_NAME}
        DESTINATION "${LIB_PATH}"
    )

    install(DIRECTORY includes/editor/
        DESTINATION "${INC_PATH}/editor"
        FILES_MATCHING PATTERN "*.h"
        PATTERN "converters" EXCLUDE
    )

    install(DIRECTORY includes/viewport/
        DESTINATION "${INC_PATH}/viewport"
        FILES_MATCHING PATTERN "*.h"
    )

endif()
