#!/bin/bash

# Script to generate project resources using Thunder Engine Builder
# Generates resources for all .trc files in the project

# Determine script directory
SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
PROJECT_ROOT="$( cd "$SCRIPT_DIR/.." && pwd )"

# Read SDK version from version.cfg
SDK_VERSION=$(cat "$PROJECT_ROOT/version.cfg" 2>/dev/null || echo "2027.1")

# Determine platform and architecture
if [[ "$OSTYPE" == "msys" || "$OSTYPE" == "cygwin" || "$OSTYPE" == "win32" ]]; then
    OS_NAME="windows"
    ARCH="x86_64"
    BUILDER_EXE="$PROJECT_ROOT/release/install-root/sdk/$SDK_VERSION/$OS_NAME/$ARCH/bin/Builder.exe"
elif [[ "$OSTYPE" == "darwin"* ]]; then
    OS_NAME="macos"
    ARCH="arm64"
    BUILDER_EXE="$PROJECT_ROOT/release/install-root/sdk/$SDK_VERSION/$OS_NAME/$ARCH/bin/Builder"
else
    OS_NAME="linux"
    ARCH="x86_64"
    BUILDER_EXE="$PROJECT_ROOT/release/install-root/sdk/$SDK_VERSION/$OS_NAME/$ARCH/bin/Builder"
fi

# Convert Windows paths to Unix-style if needed (for Git Bash/MSYS2)
if [[ "$OSTYPE" == "msys" || "$OSTYPE" == "cygwin" ]]; then
    BUILDER_EXE=$(cygpath -u "$BUILDER_EXE" 2>/dev/null || echo "$BUILDER_EXE")
fi

# Check if Builder executable exists
if [ ! -f "$BUILDER_EXE" ]; then
    echo "Error: Builder executable not found at:"
    echo "  $BUILDER_EXE"
    echo ""
    echo "Please build the project first using build-win.sh, build-osx.sh, or build-android.sh"
    exit 1
fi

echo "========================================="
echo "Thunder Engine Resource Generator"
echo "========================================="
echo "Builder: $BUILDER_EXE"
echo "========================================="
echo ""

# Find all .trc files in the project
TRC_FILES=$(find "$PROJECT_ROOT" -name "*.trc" -type f | sort)

if [ -z "$TRC_FILES" ]; then
    echo "Error: No .trc files found in project"
    exit 1
fi

# Count files
FILE_COUNT=$(echo "$TRC_FILES" | wc -l)
echo "Found $FILE_COUNT .trc file(s)"
echo ""

# Process each .trc file
SUCCESS_COUNT=0
FAIL_COUNT=0

for TRC_FILE in $TRC_FILES; do
    # Get the directory containing the .trc file (this will be the target)
    TARGET_DIR=$(dirname "$TRC_FILE")
    
    # Convert to Unix-style paths if needed
    if [[ "$OSTYPE" == "msys" || "$OSTYPE" == "cygwin" ]]; then
        TRC_FILE=$(cygpath -u "$TRC_FILE" 2>/dev/null || echo "$TRC_FILE")
        TARGET_DIR=$(cygpath -u "$TARGET_DIR" 2>/dev/null || echo "$TARGET_DIR")
    fi
    
    echo "----------------------------------------"
    echo "Processing: $TRC_FILE"
    echo "Target:     $TARGET_DIR"
    echo "----------------------------------------"
    
    # Run Builder
    "$BUILDER_EXE" --source "$TRC_FILE" --target "$TARGET_DIR"
    
    # Check exit code
    if [ $? -eq 0 ]; then
        echo "✓ Success"
        SUCCESS_COUNT=$((SUCCESS_COUNT + 1))
    else
        echo "✗ Failed"
        FAIL_COUNT=$((FAIL_COUNT + 1))
    fi
    echo ""
done

echo "========================================="
echo "Summary:"
echo "  Total:   $FILE_COUNT"
echo "  Success: $SUCCESS_COUNT"
echo "  Failed:  $FAIL_COUNT"
echo "========================================="

if [ $FAIL_COUNT -gt 0 ]; then
    exit 1
fi

exit 0
