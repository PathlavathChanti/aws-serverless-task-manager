#!/usr/bin/env bash

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"

cd "$ROOT"

export AWS_REGION=ap-south-1
export AWS_DEFAULT_REGION=ap-south-1
export AWS_PAGER=""

mkdir -p test-reports

echo "========================================"
echo "AUTOMATED INFRASTRUCTURE TESTING"
echo "========================================"

echo "[1/5] Checking testing tools"

python --version
python -m pytest --version
sam --version
cfn-lint --version

echo "[2/5] Validating deployment artifacts"

(
    cd dist
    sha256sum -c SHA256SUMS.txt
)

echo "[3/5] Running infrastructure validation"

bash infrastructure/scripts/validate.sh

echo "[4/5] Validating DynamoDB import template"

cfn-lint \
    --regions ap-south-1 \
    --template infrastructure/imports/dynamodb-import.json

echo "[5/5] Executing automated tests"

python -m pytest infrastructure/tests/ \
    -v \
    --junitxml=test-reports/infrastructure-tests.xml

echo "========================================"
echo "ALL CI INFRASTRUCTURE TESTS PASSED"
echo "========================================"
