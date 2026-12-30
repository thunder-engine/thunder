cmake_minimum_required(VERSION 3.10)

project(thunder)

set(CMAKE_INSTALL_PREFIX ${CMAKE_BINARY_DIR}/install-root)

set(COMPANY_NAME "ThunderEngine")
set(PRODUCT_NAME "Thunder Engine")
set(STUDIO_NAME "Studio")
set(BUILDER_NAME "Builder")
set(COPYRIGHT_AUTHOR "Evgeniy Prikazchikov")

set(ANDROID_VERSION "android-21")

string(TOLOWER ${CMAKE_SYSTEM_NAME} OS_NAME)

# Determine platform architecture
if(ANDROID)
    # For Android, map ABI names to standard architecture names
    if(CMAKE_ANDROID_ARCH_ABI STREQUAL "arm64-v8a")
        set(PLATFORM "${OS_NAME}/arm64")
    elseif(CMAKE_ANDROID_ARCH_ABI STREQUAL "armeabi-v7a")
        set(PLATFORM "${OS_NAME}/armv7")
    elseif(CMAKE_ANDROID_ARCH_ABI STREQUAL "x86_64")
        set(PLATFORM "${OS_NAME}/x86_64")
    elseif(CMAKE_ANDROID_ARCH_ABI STREQUAL "x86")
        set(PLATFORM "${OS_NAME}/x86")
    else()
        set(PLATFORM "${OS_NAME}/${CMAKE_ANDROID_ARCH_ABI}")
    endif()
elseif(APPLE)
    # For Apple platforms, use CMAKE_OSX_ARCHITECTURES
    if(CMAKE_OSX_ARCHITECTURES STREQUAL "arm64")
        set(PLATFORM "${OS_NAME}/arm64")
    elseif(CMAKE_OSX_ARCHITECTURES STREQUAL "x86_64")
        set(PLATFORM "${OS_NAME}/x86_64")
    else()
        set(PLATFORM "${OS_NAME}/arm64")  # Default to arm64 for Apple platforms
    endif()
elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL "AMD64" OR CMAKE_SYSTEM_PROCESSOR STREQUAL "x86_64")
    set(PLATFORM "${OS_NAME}/x86_64")
elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL "ARM64" OR CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")
    set(PLATFORM "${OS_NAME}/arm64")
elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL "ARMv7" OR CMAKE_SYSTEM_PROCESSOR STREQUAL "armv7l")
    set(PLATFORM "${OS_NAME}/armv7")
else()
    set(PLATFORM "${OS_NAME}/x86")
endif()

set(ANDROID_STL "c++_shared")

set(osxVersion "10.12")
set(iosVersion "10.0")
set(tvosVersion "10.0")

set(CMAKE_CXX_STANDARD 17)
set(standardLibrary "libc++")

# Check for mobile platforms (Android, iOS, tvOS, Emscripten)
if(EMSCRIPTEN OR ANDROID OR CMAKE_SYSTEM_NAME STREQUAL "iOS" OR CMAKE_SYSTEM_NAME STREQUAL "tvOS")
    set(desktop false)
else()
    set(desktop true)
endif()

if(APPLE)
    set(BUNDLE "/${STUDIO_NAME}.app/Contents/MacOS/")
else()
    set(BUNDLE "")
endif()

# Configure Git information
execute_process(
    COMMAND git rev-parse HEAD
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    OUTPUT_VARIABLE REVISION
    OUTPUT_STRIP_TRAILING_WHITESPACE
)

file(READ ${CMAKE_SOURCE_DIR}/legal LEGAL)
file(READ ${CMAKE_SOURCE_DIR}/version.cfg SDK_VERSION)

string(TIMESTAMP YEAR "%Y" UTC)

# Set project properties
set(COPYRIGHT_YEAR ${YEAR})
set(RESOURCE_ROOT "${CMAKE_SOURCE_DIR}/studio/bin/")

set(PREFIX "")
set(LAUNCHER_PATH "launcher")
set(SDK_PATH "sdk/${SDK_VERSION}")
set(PLATFORM_PATH "${SDK_PATH}/${PLATFORM}")
set(BIN_PATH "${PLATFORM_PATH}/bin")

if(APPLE)
	set(LIB_PATH "${BIN_PATH}${BUNDLE}")
elseif(LINUX)
    set(LIB_PATH "${PLATFORM_PATH}/lib")
else()
    set(LIB_PATH ${BIN_PATH})
endif()

set(STATIC_PATH "${PLATFORM_PATH}/static")
set(INC_PATH "${SDK_PATH}/include")
set(PLUGINS_PATH "${BIN_PATH}${BUNDLE}/plugins")

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# Add subdirectories
add_subdirectory(thirdparty)
add_subdirectory(engine)
add_subdirectory(modules)
add_subdirectory(modules/pcg)
if(desktop)
    add_subdirectory(editor)
    add_subdirectory(builder)
    add_subdirectory(tests)
    add_subdirectory(build)
    add_subdirectory(studio)
endif()

if(APPLE AND desktop)
    install(CODE "
        message(STATUS \"Signing app bundle: \${CMAKE_INSTALL_PREFIX}/${BIN_PATH}/${STUDIO_NAME}.app\")
        execute_process(
            COMMAND codesign --force --deep --verbose --sign - \"\${CMAKE_INSTALL_PREFIX}/${BIN_PATH}/${STUDIO_NAME}.app\"
            RESULT_VARIABLE SIGN_RESULT
        )
        if(NOT SIGN_RESULT EQUAL 0)
            message(FATAL_ERROR \"Codesign failed with exit code \${SIGN_RESULT}\")
        endif()
    ")
endif()
