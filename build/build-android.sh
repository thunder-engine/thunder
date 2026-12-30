#!/usr/bin/env bash

# Build script for Android (arm64-v8a, armeabi-v7a, x86_64, x86)
# Requires: CMake, Ninja, Android NDK

set -e

SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
PROJECT_ROOT="$( cd "$SCRIPT_DIR/.." && pwd )"

# Android NDK path (adjust if needed)
NDK_PATH="${ANDROID_NDK_HOME:-$HOME/Android/Sdk/ndk-bundle}"

if [ ! -d "$NDK_PATH" ]; then
    echo "Error: Android NDK not found at $NDK_PATH"
    echo "Set ANDROID_NDK_HOME environment variable or install NDK"
    exit 1
fi

TOOLCHAIN_FILE="$NDK_PATH/build/cmake/android.toolchain.cmake"

if [ ! -f "$TOOLCHAIN_FILE" ]; then
    echo "Error: Android toolchain file not found at $TOOLCHAIN_FILE"
    exit 1
fi

# Build for each ABI
ABIS=("arm64-v8a" "armeabi-v7a" "x86_64" "x86")

cd "$PROJECT_ROOT"

for ABI in "${ABIS[@]}"; do
    echo "Building for $ABI..."
    
    BUILD_DIR="release/android-$ABI"
    mkdir -p "$BUILD_DIR"
    cd "$BUILD_DIR"
    
    cmake ../.. -G "Ninja" \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=../../release/install-root \
        -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN_FILE" \
        -DANDROID_ABI="$ABI" \
        -DANDROID_PLATFORM=android-21 \
        -DANDROID_STL=c++_shared \
        -DANDROID_ARM_NEON=ON
    
    cmake --build . --config Release
    cmake --install . --config Release
    
    cd "$PROJECT_ROOT"
done

echo "Build completed. Installation directory: $PROJECT_ROOT/release/install-root"
