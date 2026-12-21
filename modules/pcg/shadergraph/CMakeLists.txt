cmake_minimum_required(VERSION 3.10)

project(shadergraph)

file(GLOB ${PROJECT_NAME}_srcFiles
    "*.cpp"
    "converter/*.cpp"
    "converter/functions/*.cpp"
    "editor/*.cpp"
    "generated/*.cpp"
)

set(${PROJECT_NAME}_incPaths
    "converter"
    "editor"
    "../../../engine/includes"
    "../../../engine/includes/resources"
    "../../../engine/includes/components"
    "../../../editor/includes"
    "../../../thirdparty/next/inc"
    "../../../thirdparty/next/inc/math"
    "../../../thirdparty/next/inc/core"
    "../../../thirdparty/pugixml/src"
    "../../../thirdparty/spirvcross/src"
    "../../../thirdparty/glsl"
    "../../../modules/editor/grapheditor/editor"
    "../../../modules/uikit/includes"
    "../../../modules/uikit/includes/components"
    "../../../modules/uikit/includes/resources"
    "../../../editor/src"
)

# This path is only needed on the BSDs
if(UNIX AND NOT APPLE AND NOT LINUX)
    set(${PROJECT_NAME}_incPaths
        ${${PROJECT_NAME}_incPaths}
        "/usr/local/include"
    )
endif()

file(GLOB ${PROJECT_NAME}_ui
    "editor/*.ui"
)

file(GLOB MOC_HEADERS
    "*.h"
    "converter/*.h"
    "converter/functions/*.h"
    "editor/*.h"
)

set( RESOURCES
    shadergraph.qrc
)

QT_ADD_RESOURCES(RES_SOURCES ${RESOURCES})
QT_WRAP_UI(UI_HEADERS ${${PROJECT_NAME}_ui})
QT_WRAP_CPP(MOC_SRCS ${MOC_HEADERS})

add_definitions (
    -DCOMPANY_NAME="${COMPANY_NAME}"
    -DEDITOR_NAME="${EDITOR_NAME}"
)

# Dynamic Library
if (desktop)
    add_library(${PROJECT_NAME} SHARED ${${PROJECT_NAME}_srcFiles} ${UI_HEADERS} ${MOC_SRCS} ${RES_SOURCES})

    target_link_libraries(${PROJECT_NAME} PRIVATE
        next-editor
        engine-editor
        graph-editor
        uikit-editor
        editor
        glsl
        spirvcross
        Qt::Core
        Qt::Gui
        Qt::Widgets
    )

    target_compile_definitions(${PROJECT_NAME} PRIVATE
        SHARED_DEFINE
    )

    target_include_directories(${PROJECT_NAME} PRIVATE ${${PROJECT_NAME}_incPaths} ${CMAKE_CURRENT_BINARY_DIR})

    set_target_properties(${PROJECT_NAME} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "../../../${PLUGINS_PATH}"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "../../../${PLUGINS_PATH}"
        FOLDER "modules/pcg"
    )

    install(TARGETS ${PROJECT_NAME} DESTINATION "${PLUGINS_PATH}")

    if (desktop AND UNIX AND NOT APPLE)
        set_target_properties(${PROJECT_NAME} PROPERTIES
            INSTALL_RPATH "$ORIGIN/../../lib"
        )

        # Solve build error using Clang on BSDs
        if (NOT LINUX)
            target_compile_options(${PROJECT_NAME} PRIVATE -fPIC)
        endif()
    endif()

    if (desktop AND APPLE)
        set_target_properties(${PROJECT_NAME} PROPERTIES
            INSTALL_NAME_DIR "@executable_path"
        )
    endif()

endif()