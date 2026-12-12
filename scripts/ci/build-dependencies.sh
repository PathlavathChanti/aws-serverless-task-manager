#!/usr/bin/env bash

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"

source "$ROOT/docker/dependencies.env"

DEPENDENCIES=/dependencies
BUILD=/build
INSTALL=/opt/aws

JOBS="${BUILD_JOBS:-2}"

mkdir -p "$DEPENDENCIES" "$BUILD" "$INSTALL"

checkout_dependency() {
    local url="$1"
    local directory="$2"
    local revision="$3"

    if [ ! -d "$directory/.git" ]; then
        git init "$directory"
        git -C "$directory" remote add origin "$url"
    fi

    git -C "$directory" fetch --depth 1 origin "$revision"

    git -C "$directory" checkout --detach FETCH_HEAD

    git -C "$directory" submodule update \
        --init --recursive --depth 1
}

echo "[1/5] Downloading AWS SDK"

checkout_dependency \
    https://github.com/aws/aws-sdk-cpp.git \
    "$DEPENDENCIES/aws-sdk-cpp" \
    "$AWS_SDK_COMMIT"

echo "[2/5] Compiling AWS SDK"

cmake \
    -S "$DEPENDENCIES/aws-sdk-cpp" \
    -B "$BUILD/aws-sdk" \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$INSTALL" \
    -DCMAKE_CXX_STANDARD=17 \
    -DBUILD_ONLY="dynamodb;eventbridge;s3" \
    -DENABLE_TESTING=OFF \
    -DAUTORUN_UNIT_TESTS=OFF \
    -DBUILD_SHARED_LIBS=OFF \
    -DENABLE_UNITY_BUILD=OFF

cmake --build "$BUILD/aws-sdk" --parallel "$JOBS"

cmake --install "$BUILD/aws-sdk"

echo "[3/5] Downloading Lambda C++ Runtime"

checkout_dependency \
    https://github.com/awslabs/aws-lambda-cpp.git \
    "$DEPENDENCIES/aws-lambda-cpp" \
    "$AWS_LAMBDA_COMMIT"

echo "[4/5] Compiling Lambda Runtime"

cmake \
    -S "$DEPENDENCIES/aws-lambda-cpp" \
    -B "$BUILD/aws-lambda-cpp" \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$INSTALL" \
    -DBUILD_SHARED_LIBS=OFF

cmake --build "$BUILD/aws-lambda-cpp" \
    --parallel "$JOBS"

cmake --install "$BUILD/aws-lambda-cpp"

echo "[5/5] Installing JSON library"

mkdir -p "$INSTALL/include/nlohmann"

curl --fail --location --retry 3 \
    "https://raw.githubusercontent.com/nlohmann/json/v${JSON_VERSION}/single_include/nlohmann/json.hpp" \
    -o "$INSTALL/include/nlohmann/json.hpp"

test -f "$INSTALL/include/nlohmann/json.hpp"

echo "========================================"
echo "DEPENDENCY INSTALLATION COMPLETED"
echo "========================================"

du -sh "$INSTALL"
