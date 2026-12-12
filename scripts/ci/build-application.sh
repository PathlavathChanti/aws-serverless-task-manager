#!/usr/bin/env bash

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"

BUILD_DIR=/build/task-manager-backend
INSTALL_DIR=/opt/aws
JOBS="${BUILD_JOBS:-2}"

cd "$ROOT"

echo "========================================"
echo "AWS TASK MANAGER BACKEND BUILD"
echo "========================================"

echo "[1/6] Checking dependencies"

test -d "$INSTALL_DIR"
test -f "$INSTALL_DIR/include/nlohmann/json.hpp"

echo "[2/6] Configuring CMake"

cmake \
    -S "$ROOT/backend" \
    -B "$BUILD_DIR" \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="$INSTALL_DIR" \
    -DCMAKE_CXX_FLAGS_RELEASE="-O3 -UNDEBUG"

echo "[3/6] Compiling C++ backend"

cmake --build "$BUILD_DIR" \
    --parallel "$JOBS"

echo "[4/6] Running C++ unit tests"

ctest \
    --test-dir "$BUILD_DIR" \
    --output-on-failure \
    --no-tests=error

echo "[5/6] Packaging Lambda functions"

cmake --build "$BUILD_DIR" \
    --target aws-lambda-package-task-api

cmake --build "$BUILD_DIR" \
    --target aws-lambda-package-event-processor

echo "[6/6] Preparing deployment artifacts"

mkdir -p "$ROOT/dist"

cp "$BUILD_DIR/task-api.zip" \
    "$ROOT/dist/task-api.zip"

cp "$BUILD_DIR/event-processor.zip" \
    "$ROOT/dist/event-processor.zip"

cd "$ROOT/dist"

sha256sum task-api.zip event-processor.zip \
    > SHA256SUMS.txt

sha256sum -c SHA256SUMS.txt

unzip -tq task-api.zip
unzip -tq event-processor.zip

ls -lh

echo "========================================"
echo "BACKEND BUILD COMPLETED SUCCESSFULLY"
echo "========================================"
