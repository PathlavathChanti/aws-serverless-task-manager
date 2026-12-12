#!/usr/bin/env bash

set -euo pipefail

PROJECT_DIR="/workspace"
BUILD_DIR="/build/task-manager-backend"
INSTALL_DIR="/opt/aws"
DIST_DIR="$PROJECT_DIR/dist"

echo "======================================"
echo " AWS Serverless Task Manager"
echo " Automated Backend Build"
echo "======================================"

echo "[1/7] Configuring CMake..."

cmake \
    -S "$PROJECT_DIR/backend" \
    -B "$BUILD_DIR" \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="$INSTALL_DIR"

echo "[2/7] Compiling backend..."

cmake --build "$BUILD_DIR" --parallel 1

echo "[3/7] Running offline tests..."

ctest \
    --test-dir "$BUILD_DIR" \
    --output-on-failure

echo "[4/7] Packaging Task API Lambda..."

cmake --build "$BUILD_DIR" \
    --target aws-lambda-package-task-api \
    --parallel 1

echo "[5/7] Packaging Event Processor Lambda..."

cmake --build "$BUILD_DIR" \
    --target aws-lambda-package-event-processor \
    --parallel 1

echo "[6/7] Verifying deployment packages..."

for name in task-api event-processor
do
    package="$BUILD_DIR/$name.zip"

    unzip -t "$package"

    if ! unzip -Z1 "$package" | grep -x bootstrap
    then
        echo "ERROR: Bootstrap missing in $name"
        exit 1
    fi
done

echo "[7/7] Copying deployment packages..."

mkdir -p "$DIST_DIR"

cp "$BUILD_DIR/task-api.zip" "$DIST_DIR/"
cp "$BUILD_DIR/event-processor.zip" "$DIST_DIR/"

echo "Generating SHA256 checksums..."

cd "$DIST_DIR"

sha256sum task-api.zip event-processor.zip \
    > SHA256SUMS.txt

echo "======================================"
echo " BUILD COMPLETED SUCCESSFULLY"
echo "======================================"

ls -lh "$DIST_DIR"

cat "$DIST_DIR/SHA256SUMS.txt"
