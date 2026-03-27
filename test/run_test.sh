#!/bin/bash
# Run the cpython-method-def check against the test file.
# Usage: ./test/run_test.sh [path/to/build]

set -e

BUILD_DIR="${1:-build}"
PLUGIN="$BUILD_DIR/ClangTidyCPython.so"
PYTHON_INCLUDE=$(python3 -c "import sysconfig; print(sysconfig.get_path('include'))")

if [ ! -f "$PLUGIN" ]; then
    echo "Plugin not found at $PLUGIN"
    echo "Build first: cmake -B build && cmake --build build"
    exit 1
fi

echo "=== Running cpython-method-def check ==="
clang-tidy \
    --load="$PLUGIN" \
    --checks='-*,cpython-method-def' \
    --warnings-as-errors='*' \
    test/method_def_test.c \
    -- -isystem"$PYTHON_INCLUDE"

echo "exit: $?"
