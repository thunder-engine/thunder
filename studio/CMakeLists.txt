cmake_minimum_required(VERSION 3.10)

project(studio)

file(GLOB_RECURSE ${PROJECT_NAME}_srcFiles CONFIGURE_DEPENDS
    "generated/*.cpp"
    "src/*.cpp"
    "src/*.h"
    "src/main/*.cpp"
    "src/managers/assetimporter/*.cpp"
    "src/managers/toolwindowmanager/*.cpp"
    "src/screens/console/*.cpp"
    "src/screens/contentbrowser/*.cpp"
    "src/screens/editorsettings/*.cpp"
    "src/screens/objecthierarchy/*.cpp"
    "src/screens/preview/*.cpp"
    "src/screens/propertybrowser/*.cpp"
    "src/screens/scenecomposer/*.cpp"
    "src/screens/welcomescreen/*.cpp"
)

# Add resource files for Windows and macOS (matching QBS behavior)
if(WIN32)
    set(${PROJECT_NAME}_srcFiles
        ${${PROJECT_NAME}_srcFiles}
        "res/icon.rc"
    )
elseif(APPLE)
    set(${PROJECT_NAME}_srcFiles
        ${${PROJECT_NAME}_srcFiles}
        "res/app-Info.plist"
    )
endif()

set(${PROJECT_NAME}_incPaths
    "src"
	"src/screens"
    "../"
    "../common"
    "../engine/includes"
    "../engine/includes/resources"
    "../engine/includes/components"
    "../editor/includes"
    "../modules/uikit/includes"
    "../modules/uikit/includes/components"
    "../modules/uikit/includes/resources"
    "../thirdparty/glfw/include"
    "../thirdparty/next/inc"
    "../thirdparty/next/inc/math"
    "../thirdparty/next/inc/core"
    "../thirdparty/next/inc/anim"
    "../thirdparty/next/inc/os"
)

# This path is only needed on the BSDs
if(UNIX AND NOT APPLE AND NOT LINUX)
    set(${PROJECT_NAME}_incPaths
        ${${PROJECT_NAME}_incPaths}
        "/usr/local/include"
    )
endif()

add_definitions (
    -DCOMPANY_NAME="${COMPANY_NAME}"
    -DSTUDIO_NAME="${STUDIO_NAME}"
    -DPRODUCT_NAME="${PRODUCT_NAME}"
    -DSDK_VERSION="${SDK_VERSION}"
    -DREVISION="${REVISION}"
)

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${${PROJECT_NAME}_srcFiles})

if(desktop)
    add_executable(${STUDIO_NAME} ${${PROJECT_NAME}_srcFiles})

    target_link_libraries(${STUDIO_NAME} PRIVATE
        next-editor
        engine-editor
        uikit-editor
        editor
    )

    target_compile_definitions(${STUDIO_NAME} PRIVATE
        SHARED_DEFINE
    )

    target_include_directories(${STUDIO_NAME} PRIVATE ${${PROJECT_NAME}_incPaths} ${CMAKE_CURRENT_BINARY_DIR})

    if(APPLE)
        # Set Info.plist for macOS bundle (matching QBS behavior)
        set_target_properties(${STUDIO_NAME} PROPERTIES
            MACOSX_BUNDLE TRUE
            MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/res/app-Info.plist"
            MACOSX_BUNDLE_BUNDLE_NAME "${STUDIO_NAME}"
            MACOSX_BUNDLE_GUI_IDENTIFIER "org.thunderengine.${STUDIO_NAME}"
            MACOSX_BUNDLE_BUNDLE_VERSION "${SDK_VERSION}"
            MACOSX_BUNDLE_SHORT_VERSION_STRING "${SDK_VERSION}"
            INSTALL_RPATH "@executable_path;@executable_path/../Frameworks"
            BUILD_WITH_INSTALL_RPATH TRUE
        )

    elseif(UNIX AND NOT APPLE)
        set_target_properties(${STUDIO_NAME} PROPERTIES
            INSTALL_RPATH "$ORIGIN/../lib"
        )

        # Solve build error using Clang on BSDs
        if(NOT LINUX)
            target_compile_options(${STUDIO_NAME} PRIVATE -fPIC)
        endif()
    endif()

    set_target_properties(${STUDIO_NAME} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "../${BIN_PATH}"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "../${BIN_PATH}"
    )

    install(TARGETS ${STUDIO_NAME}
        DESTINATION "${BIN_PATH}"
    )

    # Install macOS icon (matching QBS behavior)
    if(APPLE)
        install(FILES "res/icons/thunder.icns"
            DESTINATION "${BIN_PATH}/${STUDIO_NAME}.app/Contents/Resources"
        )

        if(OPENSSL_FOUND)
            install(CODE
                "
                set(bundle_dir \"\${CMAKE_INSTALL_PREFIX}/${BIN_PATH}/${STUDIO_NAME}.app/Contents/MacOS\")
                set(bundle_app \"\${CMAKE_INSTALL_PREFIX}/${BIN_PATH}/${STUDIO_NAME}.app\")

                execute_process(
                    COMMAND \"${CMAKE_COMMAND}\" -E copy_if_different
                        \"${OPENSSL_SSL_LIBRARY}\"
                        \"\${bundle_dir}/libssl.dylib\"
                    RESULT_VARIABLE ssl_copy_result
                )
                if(NOT ssl_copy_result EQUAL 0)
                    message(FATAL_ERROR \"Failed to copy libssl.dylib to the Studio bundle\")
                endif()

                execute_process(
                    COMMAND \"${CMAKE_COMMAND}\" -E copy_if_different
                        \"${OPENSSL_CRYPTO_LIBRARY}\"
                        \"\${bundle_dir}/libcrypto.dylib\"
                    RESULT_VARIABLE crypto_copy_result
                )
                if(NOT crypto_copy_result EQUAL 0)
                    message(FATAL_ERROR \"Failed to copy libcrypto.dylib to the Studio bundle\")
                endif()

                foreach(target_file
                    \"\${CMAKE_INSTALL_PREFIX}/${BIN_PATH}/${STUDIO_NAME}.app/Contents/MacOS/Studio\"
                    \"\${bundle_dir}/libeditor.dylib\"
                    \"\${bundle_dir}/libnext-editor.dylib\"
                    \"\${bundle_dir}/plugins/libbuildtools.dylib\")
                    if(EXISTS \"\${target_file}\")
                        execute_process(
                            COMMAND install_name_tool -change
                                \"${OPENSSL_SSL_LIBRARY}\"
                                \"@executable_path/libssl.dylib\"
                                \"\${target_file}\"
                            RESULT_VARIABLE ssl_patch_result
                        )
                        if(NOT ssl_patch_result EQUAL 0)
                            message(FATAL_ERROR \"Failed to patch OpenSSL SSL path in \${target_file}\")
                        endif()

                        execute_process(
                            COMMAND install_name_tool -change
                                \"${OPENSSL_CRYPTO_LIBRARY}\"
                                \"@executable_path/libcrypto.dylib\"
                                \"\${target_file}\"
                            RESULT_VARIABLE crypto_patch_result
                        )
                        if(NOT crypto_patch_result EQUAL 0)
                            message(FATAL_ERROR \"Failed to patch OpenSSL crypto path in \${target_file}\")
                        endif()
                    endif()
                endforeach()

                execute_process(
                    COMMAND codesign --force --deep --sign -
                        \"\${bundle_app}\"
                    RESULT_VARIABLE codesign_result
                )
                if(NOT codesign_result EQUAL 0)
                    message(FATAL_ERROR \"Failed to re-sign the Studio bundle\")
                endif()
                "
            )
        endif()
    endif()

endif()
