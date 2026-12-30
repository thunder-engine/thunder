#!/usr/bin/env bash

# Build script for macOS (arm64)
# Requires: CMake, Xcode Command Line Tools, OpenSSL (via Homebrew)

set -e

SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
PROJECT_ROOT="$( cd "$SCRIPT_DIR/.." && pwd )"

# Install dependencies if needed
if ! command -v brew &> /dev/null; then
    echo "Error: Homebrew is required. Install it from https://brew.sh"
    exit 1
fi

if ! brew list openssl &> /dev/null; then
    echo "Installing OpenSSL..."
    brew install openssl
fi

# Configure and build
cd "$PROJECT_ROOT"
mkdir -p release
cd release

cmake .. -G "Xcode" \
    -DCMAKE_INSTALL_PREFIX=../release/install-root \
    -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=10.15

cmake --build . --config Release
cmake --install . --config Release

echo "Build completed. Installation directory: $PROJECT_ROOT/release/install-root"
