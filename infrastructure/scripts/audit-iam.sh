#!/usr/bin/env bash

set -euo pipefail

PROFILE="task-manager-infra"

export AWS_PAGER=""
export AWS_REGION=ap-south-1
export AWS_DEFAULT_REGION=ap-south-1

echo "========================================"
echo "TASK MANAGER IAM SECURITY AUDIT"
echo "========================================"

echo ""
echo "[1/5] Verifying AWS identity"

IDENTITY=$(aws sts get-caller-identity \
    --profile "$PROFILE")

echo "$IDENTITY" | jq .

ACCOUNT_ID=$(echo "$IDENTITY" | jq -r '.Account')
CALLER_ARN=$(echo "$IDENTITY" | jq -r '.Arn')

case "$CALLER_ARN" in
    *AWSReservedSSO_TaskManagerInfrastructureReview_*)
        echo "[PASS] Infrastructure reviewer identity"
        ;;
    *)
        echo "[FAIL] Unexpected AWS identity"
        exit 1
        ;;
esac

echo ""
echo "[2/5] Inspecting execution roles"

for ROLE in \
    TaskAPIExecutionRole \
    EventProcessorExecutionRole \
    TaskManagerAPIGatewayLoggingRole
do
    echo ""
    echo "===== $ROLE ====="

    aws iam get-role \
        --role-name "$ROLE" \
        --profile "$PROFILE" \
        --query 'Role.AssumeRolePolicyDocument'

    aws iam list-attached-role-policies \
        --role-name "$ROLE" \
        --profile "$PROFILE"

    aws iam list-role-policies \
        --role-name "$ROLE" \
        --profile "$PROFILE"
done

echo ""
echo "[3/5] Inspecting managed policies"

for POLICY in \
    TaskAPIAccessPolicy \
    EventProcessorAccessPolicy
do
    echo ""
    echo "===== $POLICY ====="

    POLICY_ARN="arn:aws:iam::$ACCOUNT_ID:policy/$POLICY"

    VERSION=$(aws iam get-policy \
        --policy-arn "$POLICY_ARN" \
        --profile "$PROFILE" \
        --query 'Policy.DefaultVersionId' \
        --output text)

    aws iam get-policy-version \
        --policy-arn "$POLICY_ARN" \
        --version-id "$VERSION" \
        --profile "$PROFILE" \
        --query 'PolicyVersion.Document'
done

echo ""
echo "[4/5] Inspecting Lambda invocation permissions"

for FUNCTION in TaskAPIFunction EventProcessorFunction
do
    echo ""
    echo "===== $FUNCTION ====="

    aws lambda get-policy \
        --function-name "$FUNCTION" \
        --profile "$PROFILE" \
        --query Policy \
        --output text | jq .
done

echo ""
echo "[5/5] Checking CloudFormation stacks"

aws cloudformation list-stacks \
    --profile "$PROFILE" \
    --query 'StackSummaries[?StackStatus!=`DELETE_COMPLETE`].{Name:StackName,Status:StackStatus}'

echo ""
echo "========================================"
echo "IAM AUDIT DATA COLLECTION COMPLETED"
echo "========================================"
