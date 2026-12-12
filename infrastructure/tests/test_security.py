from pathlib import Path
import pytest

from cfn_loader import load_template


ROOT = Path(__file__).resolve().parents[2]


@pytest.fixture(scope="module")
def resources():
    template = load_template(
        ROOT / "infrastructure/templates/template.yaml"
    )

    return template["Resources"]


def find_resources(resources, resource_type):
    return [
        resource
        for resource in resources.values()
        if resource["Type"] == resource_type
    ]


def test_s3_public_access_blocked(resources):
    buckets = find_resources(
        resources,
        "AWS::S3::Bucket"
    )

    assert buckets

    for bucket in buckets:
        config = bucket["Properties"][
            "PublicAccessBlockConfiguration"
        ]

        assert config["BlockPublicAcls"] is True
        assert config["BlockPublicPolicy"] is True
        assert config["IgnorePublicAcls"] is True
        assert config["RestrictPublicBuckets"] is True


def test_s3_encryption_enabled(resources):
    buckets = find_resources(
        resources,
        "AWS::S3::Bucket"
    )

    assert buckets

    for bucket in buckets:
        rules = bucket["Properties"][
            "BucketEncryption"
        ]["ServerSideEncryptionConfiguration"]

        assert any(
            rule["ServerSideEncryptionByDefault"][
                "SSEAlgorithm"
            ] == "AES256"
            for rule in rules
        )


def test_s3_retention_policy(resources):
    buckets = find_resources(
        resources,
        "AWS::S3::Bucket"
    )

    assert buckets

    for bucket in buckets:
        assert bucket["DeletionPolicy"] == "Retain"
        assert bucket["UpdateReplacePolicy"] == "Retain"


def test_lambda_iam_roles(resources):
    roles = find_resources(
        resources,
        "AWS::IAM::Role"
    )

    assert len(roles) >= 2


def test_lambda_trust_policy(resources):
    roles = find_resources(
        resources,
        "AWS::IAM::Role"
    )

    assert roles

    for role in roles:
        statements = role["Properties"][
            "AssumeRolePolicyDocument"
        ]["Statement"]

        assert any(
            statement.get("Effect") == "Allow"
            and statement.get("Principal", {}).get(
                "Service"
            ) in (
                "lambda.amazonaws.com",
                ["lambda.amazonaws.com"]
            )
            for statement in statements
        )


def test_no_unrestricted_inline_iam_actions(resources):
    roles = find_resources(
        resources,
        "AWS::IAM::Role"
    )

    for role in roles:
        policies = role["Properties"].get(
            "Policies", []
        )

        for policy in policies:
            statements = policy["PolicyDocument"][
                "Statement"
            ]

            for statement in statements:
                if statement.get("Effect") != "Allow":
                    continue

                actions = statement.get("Action", [])

                if isinstance(actions, str):
                    actions = [actions]

                for action in actions:
                    assert "*" not in action, (
                        f"Wildcard action: {action}"
                    )


def test_lambda_invocation_permission(resources):
    permissions = find_resources(
        resources,
        "AWS::Lambda::Permission"
    )

    assert permissions

    event_permissions = [
        permission["Properties"]
        for permission in permissions
        if permission["Properties"].get(
            "Principal"
        ) == "events.amazonaws.com"
    ]

    assert event_permissions

    for permission in event_permissions:
        assert "SourceArn" in permission
        assert permission["Action"] == (
            "lambda:InvokeFunction"
        )


def test_private_inventory_not_tracked():
    gitignore = (
        ROOT / ".gitignore"
    ).read_text().splitlines()

    assert "/infrastructure/inventory/" in gitignore
    assert "/dist/" in gitignore
    assert "/release/" in gitignore
