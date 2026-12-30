#!/usr/bin/env bash

# Build script for Windows (MSVC 2022)
# Requires: CMake, Ninja, Visual Studio 2022

set -e

SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
PROJECT_ROOT="$( cd "$SCRIPT_DIR/.." && pwd )"

# Configure and build
cd "$PROJECT_ROOT"
mkdir -p release
cd release

cmake .. -G "Ninja" \
    -A x64 \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=../release/install-root

cmake --build . --config Release
cmake --install . --config Release

echo "Build completed. Installation directory: $PROJECT_ROOT/release/install-root"
