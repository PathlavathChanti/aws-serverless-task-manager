#!/usr/bin/env bash

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"

cd "$ROOT_DIR"

export SAM_CLI_TELEMETRY=0
export AWS_REGION=ap-south-1
export AWS_DEFAULT_REGION=ap-south-1

echo "========================================"
echo "TASK MANAGER INFRASTRUCTURE VALIDATION"
echo "========================================"

echo ""
echo "[1/7] Checking required tools"

for TOOL in sam cfn-lint jq unzip sha256sum
do
    command -v "$TOOL" >/dev/null || {
        echo "[FAIL] Missing tool: $TOOL"
        exit 1
    }
done

sam --version
cfn-lint --version

echo ""
echo "[2/7] Checking required files"

for FILE in \
    infrastructure/templates/template.yaml \
    infrastructure/templates/existing-resources.yaml \
    infrastructure/parameters/dev.json \
    dist/task-api.zip \
    dist/event-processor.zip \
    dist/SHA256SUMS.txt
do
    if [ ! -s "$FILE" ]; then
        echo "[FAIL] Missing or empty file: $FILE"
        exit 1
    fi

    echo "[PASS] $FILE"
done

echo ""
echo "[3/7] Validating environment parameters"

jq empty infrastructure/parameters/dev.json

echo "[PASS] Environment parameters"

echo ""
echo "[4/7] Validating Lambda packages"

(
    cd dist
    sha256sum -c SHA256SUMS.txt
)

for PACKAGE in task-api.zip event-processor.zip
do
    unzip -tq "dist/$PACKAGE"

    unzip -Z1 "dist/$PACKAGE" | grep -x bootstrap

    echo "[PASS] $PACKAGE"
done

echo ""
echo "[5/7] Validating existing resources template"

cfn-lint \
    --regions "$AWS_REGION" \
    --template infrastructure/templates/existing-resources.yaml

echo "[PASS] Existing resources template"

echo ""
echo "[6/7] Validating SAM template"

sam validate \
    --lint \
    --template-file infrastructure/templates/template.yaml \
    --region "$AWS_REGION"

echo "[PASS] SAM template"

echo ""
echo "[7/7] Independent CloudFormation linting"

cfn-lint \
    --regions "$AWS_REGION" \
    --template infrastructure/templates/template.yaml

echo "[PASS] CloudFormation linting"

echo ""
echo "========================================"
echo "ALL INFRASTRUCTURE VALIDATIONS PASSED"
echo "========================================"
