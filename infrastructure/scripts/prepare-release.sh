#!/usr/bin/env bash

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"

cd "$ROOT_DIR"

export AWS_REGION=ap-south-1
export AWS_DEFAULT_REGION=ap-south-1
export SAM_CLI_TELEMETRY=0

echo "========================================"
echo "TASK MANAGER RELEASE PREPARATION"
echo "========================================"

echo ""
echo "[1/6] Checking required tools"

for TOOL in sam cfn-lint jq unzip sha256sum file python3
do
    command -v "$TOOL" >/dev/null || {
        echo "[FAIL] Missing tool: $TOOL"
        exit 1
    }
done

echo "[PASS] Required tools"

echo ""
echo "[2/6] Running infrastructure validation"

bash infrastructure/scripts/validate.sh

echo ""
echo "[3/6] Inspecting Lambda executables"

TEMP_DIR=$(mktemp -d)

trap 'rm -rf "$TEMP_DIR"' EXIT

for PACKAGE in task-api event-processor
do
    echo ""
    echo "Inspecting $PACKAGE"

    PACKAGE_DIR="$TEMP_DIR/$PACKAGE"

    mkdir -p "$PACKAGE_DIR"

    unzip -q "dist/$PACKAGE.zip" -d "$PACKAGE_DIR"

    if [ ! -f "$PACKAGE_DIR/bootstrap" ]; then
        echo "[FAIL] Missing bootstrap"
        exit 1
    fi

    if [ ! -x "$PACKAGE_DIR/bootstrap" ]; then
        echo "[FAIL] Bootstrap is not executable"
        exit 1
    fi

    echo "[PASS] Bootstrap exists and is executable"

    file "$PACKAGE_DIR/bootstrap"

    BINARY_FOUND=0

    while IFS= read -r -d '' BINARY
    do
        DESCRIPTION=$(file -b "$BINARY")

        if [[ "$DESCRIPTION" == *"ELF 64-bit"* ]] &&
           [[ "$DESCRIPTION" == *"x86-64"* ]] &&
           [[ "$DESCRIPTION" == *"executable"* ]] &&
           [[ -x "$BINARY" ]]; then

            echo "[PASS] Compiled executable: $BINARY"
            echo "$DESCRIPTION"

            BINARY_FOUND=1
        fi

    done < <(find "$PACKAGE_DIR" -type f -print0)

    if [ "$BINARY_FOUND" -ne 1 ]; then
        echo "[FAIL] No executable x86-64 ELF binary found"
        exit 1
    fi

    echo "[PASS] $PACKAGE architecture validation"
done

echo ""

echo "[4/6] Preparing release directory"

mkdir -p release/dist
mkdir -p release/infrastructure/templates
mkdir -p release/infrastructure/parameters

cp dist/task-api.zip release/dist/
cp dist/event-processor.zip release/dist/
cp dist/SHA256SUMS.txt release/dist/

cp infrastructure/templates/template.yaml \
    release/infrastructure/templates/

cp infrastructure/parameters/dev.json \
    release/infrastructure/parameters/

cp infrastructure/samconfig.toml \
    release/infrastructure/

echo "[PASS] Release files copied"

echo ""
echo "[5/6] Generating release manifest"

python3 - <<'PY'
import hashlib
import json
from datetime import datetime, timezone
from pathlib import Path

release = Path("release")

files = [
    "dist/task-api.zip",
    "dist/event-processor.zip",
    "infrastructure/templates/template.yaml",
    "infrastructure/parameters/dev.json",
    "infrastructure/samconfig.toml"
]

manifest = {
    "project": "AWS-Serverless-Task-Manager",
    "createdAt": datetime.now(timezone.utc).isoformat(),
    "runtime": "provided.al2023",
    "architecture": "x86_64",
    "region": "ap-south-1",
    "files": []
}

for name in files:
    path = release / name

    manifest["files"].append({
        "name": name,
        "sizeBytes": path.stat().st_size,
        "sha256": hashlib.sha256(path.read_bytes()).hexdigest()
    })

output = release / "release-manifest.json"

output.write_text(
    json.dumps(manifest, indent=2) + "\n"
)

print("[PASS] Release manifest generated")
PY

echo ""
echo "[6/6] Validating release artifacts"

(
    cd release/dist
    sha256sum -c SHA256SUMS.txt
)

sam validate --lint \
    --template-file release/infrastructure/templates/template.yaml \
    --region "$AWS_REGION"

echo ""
echo "========================================"
echo "RELEASE PREPARATION SUCCESSFUL"
echo "No AWS resources were created or modified"
echo "========================================"
