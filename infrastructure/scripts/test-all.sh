#!/usr/bin/env bash

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"

cd "$ROOT"

echo "========================================"
echo "AWS SERVERLESS TASK MANAGER"
echo "AUTOMATED INFRASTRUCTURE TESTING"
echo "========================================"

echo "[1/3] Validating infrastructure templates"

bash infrastructure/scripts/validate.sh

echo "[2/3] Validating DynamoDB import template"

cfn-lint \
  --regions ap-south-1 \
  --template infrastructure/imports/dynamodb-import.json

echo "[3/3] Running automated infrastructure tests"

python -m pytest infrastructure/tests/ -v

echo "========================================"
echo "ALL INFRASTRUCTURE TESTS PASSED"
echo "========================================"
