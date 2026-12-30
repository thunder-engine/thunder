cmake_minimum_required(VERSION 3.10)

project(builder)

file(GLOB ${PROJECT_NAME}_srcFiles
    "*.cpp"
)

set(${PROJECT_NAME}_incPaths
    "src"
    "../"
    "../common"
    "../engine/includes"
    "../engine/includes/resources"
    "../engine/includes/components"
    "../editor/includes"
    "../thirdparty/next/inc"
    "../thirdparty/next/inc/math"
    "../thirdparty/next/inc/core"
    "../thirdparty/next/inc/anim"
    "../thirdparty/next/inc/os"
    "../thirdparty/zlib/src"
    "../thirdparty/minizip"
    "../thirdparty/pugixml/src"
)

if(APPLE)
    set_target_properties(${BUILDER_NAME} PROPERTIES
        INSTALL_RPATH "@executable_path;@executable_path/../Frameworks"
    )
elseif(UNIX)
    set_target_properties(${BUILDER_NAME} PROPERTIES
        INSTALL_RPATH "$ORIGIN/../lib"
    )

    # Solve build error using Clang on BSDs
    if(NOT LINUX)
        target_compile_options(${BUILDER_NAME} PRIVATE -fPIC)
    endif()
endif()


add_definitions (
    -DCOMPANY_NAME="${COMPANY_NAME}"
    -DBUILDER_NAME="${BUILDER_NAME}"
    -DPRODUCT_NAME="${PRODUCT_NAME}"
    -DSDK_VERSION="${SDK_VERSION}"
    -DREVISION="${REVISION}"
)

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${${PROJECT_NAME}_srcFiles})

if(desktop)
    add_executable(${BUILDER_NAME} ${${PROJECT_NAME}_srcFiles})

    target_link_libraries(${BUILDER_NAME} PRIVATE
        zlib-editor
        next-editor
        engine-editor
        minizip
        pugixml
        editor
    )

    target_compile_definitions(${BUILDER_NAME} PRIVATE
        SHARED_DEFINE
        BUILDER_NAME
    )

    target_include_directories(${BUILDER_NAME} PRIVATE ${${PROJECT_NAME}_incPaths} ${CMAKE_CURRENT_BINARY_DIR})

    if(UNIX AND NOT APPLE)
        set_target_properties(${BUILDER_NAME} PROPERTIES
            INSTALL_RPATH "$ORIGIN/../lib"
        )

        # Solve build error using Clang on BSDs
        if(NOT LINUX)
            target_compile_options(${BUILDER_NAME} PRIVATE -fPIC)
        endif()
    endif()

    set_target_properties(${BUILDER_NAME} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "../${BIN_PATH}"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "../${BIN_PATH}"
    )

	if(APPLE)
		install(TARGETS ${BUILDER_NAME} DESTINATION "${BIN_PATH}${BUNDLE}")
	else()
		install(TARGETS ${BUILDER_NAME} DESTINATION "${BIN_PATH}")
	endif()

endif()
