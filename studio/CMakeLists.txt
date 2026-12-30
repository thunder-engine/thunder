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
                set(patched_ssl_files 0)
                set(patched_crypto_files 0)
                message(STATUS \"[Studio bundle] Starting OpenSSL install processing: \${bundle_app}\")

                execute_process(
                    COMMAND \"${CMAKE_COMMAND}\" -E copy_if_different
                        \"${OPENSSL_SSL_LIBRARY}\"
                        \"\${bundle_dir}/libssl.dylib\"
                    RESULT_VARIABLE ssl_copy_result
                )
                if(NOT ssl_copy_result EQUAL 0)
                    message(FATAL_ERROR \"Failed to copy libssl.dylib to the Studio bundle\")
                endif()
                message(STATUS \"[Studio bundle] Copied libssl.dylib\")

                execute_process(
                    COMMAND \"${CMAKE_COMMAND}\" -E copy_if_different
                        \"${OPENSSL_CRYPTO_LIBRARY}\"
                        \"\${bundle_dir}/libcrypto.dylib\"
                    RESULT_VARIABLE crypto_copy_result
                )
                if(NOT crypto_copy_result EQUAL 0)
                    message(FATAL_ERROR \"Failed to copy libcrypto.dylib to the Studio bundle\")
                endif()
                message(STATUS \"[Studio bundle] Copied libcrypto.dylib\")

                execute_process(
                    COMMAND install_name_tool -id
                        \"@executable_path/libssl.dylib\"
                        \"\${bundle_dir}/libssl.dylib\"
                    RESULT_VARIABLE ssl_id_result
                    OUTPUT_VARIABLE ssl_id_output
                    ERROR_VARIABLE ssl_id_error
                )
                if(NOT ssl_id_result EQUAL 0)
                    message(FATAL_ERROR \"Failed to set libssl.dylib install name: \${ssl_id_output}\${ssl_id_error}\")
                endif()
                message(STATUS \"[Studio bundle] Set libssl.dylib install name\")

                execute_process(
                    COMMAND install_name_tool -id
                        \"@executable_path/libcrypto.dylib\"
                        \"\${bundle_dir}/libcrypto.dylib\"
                    RESULT_VARIABLE crypto_id_result
                    OUTPUT_VARIABLE crypto_id_output
                    ERROR_VARIABLE crypto_id_error
                )
                if(NOT crypto_id_result EQUAL 0)
                    message(FATAL_ERROR \"Failed to set libcrypto.dylib install name: \${crypto_id_output}\${crypto_id_error}\")
                endif()
                message(STATUS \"[Studio bundle] Set libcrypto.dylib install name\")

                file(GLOB_RECURSE bundle_mach_o \"\${bundle_app}/*\")
                foreach(target_file IN LISTS bundle_mach_o)
                    if(NOT EXISTS \"\${target_file}\")
                        continue()
                    endif()

                    if(NOT target_file MATCHES \"\\.dylib$\" AND
                       NOT target_file MATCHES \"${STUDIO_NAME}$\")
                        continue()
                    endif()
                    message(STATUS \"[Studio bundle] Inspecting dependency paths: \${target_file}\")

                    execute_process(
                        COMMAND otool -L \"\${target_file}\"
                        OUTPUT_VARIABLE dependencies
                        OUTPUT_STRIP_TRAILING_WHITESPACE
                        RESULT_VARIABLE otool_result
                    )
                    if(NOT otool_result EQUAL 0)
                        message(FATAL_ERROR \"Failed to inspect \${target_file}\")
                    endif()
                    message(STATUS \"[Studio bundle] otool -L output for \${target_file}:\\n\${dependencies}\")

                    string(REGEX MATCHALL \"[^\\r\\n]+\" dependency_lines \"\${dependencies}\")
                    foreach(dependency_line IN LISTS dependency_lines)
                        message(STATUS \"[Studio bundle] Dependency line: \${dependency_line}\")
                        if(dependency_line MATCHES \"^[\\t ]+([^ \\t]+)\")
                            set(dependency_path \"\${CMAKE_MATCH_1}\")

                            if(dependency_path MATCHES \"libssl\")
                                execute_process(
                                    COMMAND install_name_tool -change
                                        \"\${dependency_path}\"
                                        \"@executable_path/libssl.dylib\"
                                        \"\${target_file}\"
                                    RESULT_VARIABLE ssl_patch_result
                                    OUTPUT_VARIABLE ssl_patch_output
                                    ERROR_VARIABLE ssl_patch_error
                                )
                                if(NOT ssl_patch_result EQUAL 0)
                                    message(FATAL_ERROR \"Failed to patch SSL dependency in \${target_file}\")
                                endif()
                                math(EXPR patched_ssl_files \"\${patched_ssl_files} + 1\")
                                message(STATUS \"[Studio bundle] Patched SSL dependency in \${target_file}: \${dependency_path}\")
                                if(ssl_patch_output OR ssl_patch_error)
                                    message(STATUS \"[Studio bundle] install_name_tool SSL output: \${ssl_patch_output}\${ssl_patch_error}\")
                                endif()
                            elseif(dependency_path MATCHES \"libcrypto\")
                                execute_process(
                                    COMMAND install_name_tool -change
                                        \"\${dependency_path}\"
                                        \"@executable_path/libcrypto.dylib\"
                                        \"\${target_file}\"
                                    RESULT_VARIABLE crypto_patch_result
                                    OUTPUT_VARIABLE crypto_patch_output
                                    ERROR_VARIABLE crypto_patch_error
                                )
                                if(NOT crypto_patch_result EQUAL 0)
                                    message(FATAL_ERROR \"Failed to patch crypto dependency in \${target_file}\")
                                endif()
                                math(EXPR patched_crypto_files \"\${patched_crypto_files} + 1\")
                                message(STATUS \"[Studio bundle] Patched crypto dependency in \${target_file}: \${dependency_path}\")
                                if(crypto_patch_output OR crypto_patch_error)
                                    message(STATUS \"[Studio bundle] install_name_tool crypto output: \${crypto_patch_output}\${crypto_patch_error}\")
                                endif()
                            endif()
                        endif()
                    endforeach()
                endforeach()
                message(STATUS \"[Studio bundle] OpenSSL patch summary: SSL=\${patched_ssl_files}, crypto=\${patched_crypto_files}\")

                set(remaining_openssl_dependencies 0)
                foreach(target_file IN LISTS bundle_mach_o)
                    if(NOT EXISTS \"\${target_file}\")
                        continue()
                    endif()

                    if(NOT target_file MATCHES \"\\.dylib$\" AND
                       NOT target_file MATCHES \"${STUDIO_NAME}$\")
                        continue()
                    endif()

                    execute_process(
                        COMMAND otool -L \"\${target_file}\"
                        OUTPUT_VARIABLE dependencies_after_patch
                        ERROR_VARIABLE dependencies_after_patch_error
                        RESULT_VARIABLE verify_otool_result
                    )
                    if(NOT verify_otool_result EQUAL 0)
                        message(FATAL_ERROR \"Failed to verify dependency paths in \${target_file}: \${dependencies_after_patch_error}\")
                    endif()

                    string(REGEX MATCHALL \"[^\\r\\n]+\" dependency_lines_after_patch \"\${dependencies_after_patch}\")
                    foreach(dependency_line_after_patch IN LISTS dependency_lines_after_patch)
                        if(dependency_line_after_patch MATCHES \"^[\\t ]+([^ \\t]+)\")
                            set(dependency_path_after_patch \"\${CMAKE_MATCH_1}\")
                            if(dependency_path_after_patch MATCHES \"^/opt/homebrew/.*lib(ssl|crypto)[^/]*\\\\.dylib$\")
                                math(EXPR remaining_openssl_dependencies \"\${remaining_openssl_dependencies} + 1\")
                                message(STATUS \"[Studio bundle] Remaining Homebrew OpenSSL dependency in \${target_file}: \${dependency_path_after_patch}\")
                            endif()
                        endif()
                    endforeach()

                    if(target_file MATCHES \"/(libssl|libcrypto)\\\\.dylib$")
                        execute_process(
                            COMMAND otool -D \"\${target_file}\"
                            OUTPUT_VARIABLE install_names
                            ERROR_VARIABLE install_names_error
                            RESULT_VARIABLE install_names_result
                        )
                        if(NOT install_names_result EQUAL 0)
                            message(FATAL_ERROR \"Failed to verify install name in \${target_file}: \${install_names_error}\")
                        endif()
                        if(install_names MATCHES \"/opt/homebrew/.*lib(ssl|crypto)[^/]*\\\\.dylib\")
                            math(EXPR remaining_openssl_dependencies \"\${remaining_openssl_dependencies} + 1\")
                            message(STATUS \"[Studio bundle] Remaining Homebrew OpenSSL install name in \${target_file}:\\n\${install_names}\")
                        endif()
                    endif()
                endforeach()

                if(NOT remaining_openssl_dependencies EQUAL 0)
                    message(FATAL_ERROR \"OpenSSL patch verification failed: \${remaining_openssl_dependencies} Mach-O file(s) still reference Homebrew OpenSSL\")
                endif()
                message(STATUS \"[Studio bundle] Verified no Homebrew OpenSSL dependencies remain\")

                execute_process(
                    COMMAND codesign --force --deep --sign -
                        \"\${bundle_app}\"
                    RESULT_VARIABLE codesign_result
                )
                if(NOT codesign_result EQUAL 0)
                    message(FATAL_ERROR \"Failed to re-sign the Studio bundle\")
                endif()
                message(STATUS \"[Studio bundle] Re-signed bundle successfully: \${bundle_app}\")
                "
            )
        endif()
    endif()

endif()
