import json
from collections import Counter
from pathlib import Path

import yaml


class CloudFormationLoader(yaml.SafeLoader):
    pass


def construct_intrinsic(loader, tag, node):
    if isinstance(node, yaml.ScalarNode):
        value = loader.construct_scalar(node)
    elif isinstance(node, yaml.SequenceNode):
        value = loader.construct_sequence(node)
    else:
        value = loader.construct_mapping(node)

    return {tag: value}


CloudFormationLoader.add_multi_constructor(
    "!",
    construct_intrinsic
)

template_path = Path(
    "infrastructure/templates/template.yaml"
)

with template_path.open() as file:
    template = yaml.load(
        file,
        Loader=CloudFormationLoader
    )

resources = template.get("Resources", {})

stateful_types = {
    "AWS::DynamoDB::Table",
    "AWS::S3::Bucket",
    "AWS::RDS::DBInstance",
    "AWS::RDS::DBCluster"
}

name_properties = [
    "TableName",
    "BucketName",
    "FunctionName",
    "RoleName",
    "Name",
    "LogGroupName",
    "AlarmName",
    "DashboardName",
    "TopicName"
]

print("=" * 60)
print("TASK MANAGER INFRASTRUCTURE ANALYSIS")
print("=" * 60)

print(f"\nDeclared resources: {len(resources)}")

counts = Counter(
    resource["Type"]
    for resource in resources.values()
)

print("\n[1] RESOURCE TYPES")

for resource_type, count in sorted(counts.items()):
    print(f"{resource_type}: {count}")

print("\n[2] RESOURCE CONFIGURATION")

warnings = []
package_errors = []
iam_required = False
named_iam_required = False

for logical_id, resource in resources.items():

    resource_type = resource["Type"]
    properties = resource.get("Properties", {})

    print(f"\n{logical_id}")
    print(f"  Type: {resource_type}")

    for key in name_properties:
        if key in properties:
            print(
                f"  {key}: "
                f"{json.dumps(properties[key])}"
            )

    if resource_type.startswith("AWS::IAM::"):
        iam_required = True

        if any(
            key in properties
            for key in [
                "RoleName",
                "ManagedPolicyName",
                "UserName",
                "GroupName",
                "InstanceProfileName"
            ]
        ):
            named_iam_required = True

    if resource_type in stateful_types:

        deletion = resource.get(
            "DeletionPolicy",
            "Not explicitly configured"
        )

        replacement = resource.get(
            "UpdateReplacePolicy",
            "Not explicitly configured"
        )

        print(f"  DeletionPolicy: {deletion}")
        print(f"  UpdateReplacePolicy: {replacement}")

        if deletion != "Retain":
            warnings.append(
                f"{logical_id}: review DeletionPolicy"
            )

        if replacement != "Retain":
            warnings.append(
                f"{logical_id}: review UpdateReplacePolicy"
            )

    if resource_type == "AWS::Serverless::Function":

        code_uri = properties.get("CodeUri")

        print(f"  CodeUri: {code_uri}")

        if isinstance(code_uri, str):
            package = (
                template_path.parent / code_uri
            ).resolve()

            if package.is_file():
                print("  [PASS] Package exists")
            else:
                package_errors.append(
                    f"{logical_id}: package missing"
                )

print("\n[3] IAM CAPABILITIES")

if named_iam_required:
    print("CAPABILITY_NAMED_IAM required")
elif iam_required:
    print("CAPABILITY_IAM required")
else:
    print("No explicit IAM resources detected")

print("\n[4] SAFETY REVIEW")

if warnings:
    for warning in warnings:
        print(f"[WARNING] {warning}")
else:
    print("[PASS] Stateful resource retention checks")

if package_errors:
    for error in package_errors:
        print(f"[FAIL] {error}")

    raise SystemExit(1)

print("\n" + "=" * 60)
print("LOCAL TEMPLATE ANALYSIS COMPLETED")
print("No AWS resources were created or modified")
print("=" * 60)
