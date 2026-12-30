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
        
        # Copy OpenSSL libraries to bundle and fix paths (only if OpenSSL was found)
        if(OPENSSL_FOUND)
            add_custom_command(TARGET ${STUDIO_NAME} POST_BUILD
                # Create Frameworks directory
                COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_BUNDLE_DIR:${STUDIO_NAME}>/Contents/Frameworks"
                
                # Copy libssl
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${OPENSSL_SSL_LIBRARY}"
                    "$<TARGET_BUNDLE_DIR:${STUDIO_NAME}>/Contents/Frameworks/libssl.dylib"
                
                # Copy libcrypto
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${OPENSSL_CRYPTO_LIBRARY}"
                    "$<TARGET_BUNDLE_DIR:${STUDIO_NAME}>/Contents/Frameworks/libcrypto.dylib"
                
                # Fix paths in main executable
                COMMAND install_name_tool -change
                    "${OPENSSL_SSL_LIBRARY}"
                    "@executable_path/../Frameworks/libssl.dylib"
                    "$<TARGET_FILE:${STUDIO_NAME}>"
                
                COMMAND install_name_tool -change
                    "${OPENSSL_CRYPTO_LIBRARY}"
                    "@executable_path/../Frameworks/libcrypto.dylib"
                    "$<TARGET_FILE:${STUDIO_NAME}>"
                
                # Fix paths in editor library
                COMMAND install_name_tool -change
                    "${OPENSSL_SSL_LIBRARY}"
                    "@executable_path/../Frameworks/libssl.dylib"
                    "$<TARGET_BUNDLE_DIR:${STUDIO_NAME}>/Contents/MacOS/../Frameworks/libeditor.dylib"
                
                COMMAND install_name_tool -change
                    "${OPENSSL_CRYPTO_LIBRARY}"
                    "@executable_path/../Frameworks/libcrypto.dylib"
                    "$<TARGET_BUNDLE_DIR:${STUDIO_NAME}>/Contents/MacOS/../Frameworks/libeditor.dylib"
                
                # Fix paths in next library
                COMMAND install_name_tool -change
                    "${OPENSSL_SSL_LIBRARY}"
                    "@executable_path/../Frameworks/libssl.dylib"
                    "$<TARGET_BUNDLE_DIR:${STUDIO_NAME}>/Contents/MacOS/../Frameworks/libnext-editor.dylib"
                
                COMMAND install_name_tool -change
                    "${OPENSSL_CRYPTO_LIBRARY}"
                    "@executable_path/../Frameworks/libcrypto.dylib"
                    "$<TARGET_BUNDLE_DIR:${STUDIO_NAME}>/Contents/MacOS/../Frameworks/libnext-editor.dylib"
                
                # Fix paths in buildtools plugin
                COMMAND install_name_tool -change
                    "${OPENSSL_SSL_LIBRARY}"
                    "@executable_path/../Frameworks/libssl.dylib"
                    "$<TARGET_BUNDLE_DIR:${STUDIO_NAME}>/Contents/MacOS/../Frameworks/plugins/libbuildtools.dylib"
                
                COMMAND install_name_tool -change
                    "${OPENSSL_CRYPTO_LIBRARY}"
                    "@executable_path/../Frameworks/libcrypto.dylib"
                    "$<TARGET_BUNDLE_DIR:${STUDIO_NAME}>/Contents/MacOS/../Frameworks/plugins/libbuildtools.dylib"
                
                COMMENT "Bundling OpenSSL libraries and fixing paths"
            )
            
            # Re-sign the bundle after modifying libraries
            add_custom_command(TARGET ${STUDIO_NAME} POST_BUILD
                COMMAND codesign --force --deep --sign - "$<TARGET_BUNDLE_DIR:${STUDIO_NAME}>"
                COMMENT "Re-signing bundle after bundling OpenSSL"
            )
        endif()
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
    endif()

endif()
