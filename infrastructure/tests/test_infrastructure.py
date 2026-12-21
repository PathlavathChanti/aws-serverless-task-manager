from pathlib import Path
import json
import pytest

from cfn_loader import load_template


ROOT = Path(__file__).resolve().parents[2]

TEMPLATE = (
    ROOT / "infrastructure/templates/template.yaml"
)

IMPORT_TEMPLATE = (
    ROOT / "infrastructure/imports/dynamodb-import.json"
)

IMPORT_MAPPING = (
    ROOT / "infrastructure/imports/dynamodb-resources.json"
)


@pytest.fixture(scope="module")
def template():
    return load_template(TEMPLATE)


@pytest.fixture(scope="module")
def resources(template):
    return template["Resources"]


def find_resources(resources, resource_type):
    return [
        resource
        for resource in resources.values()
        if resource["Type"] == resource_type
    ]


def test_sam_transform(template):
    assert template["Transform"] == (
        "AWS::Serverless-2016-10-31"
    )


def test_two_lambda_functions(resources):
    functions = find_resources(
        resources,
        "AWS::Serverless::Function"
    )

    assert len(functions) == 2


def test_lambda_runtime(template):
    config = template["Globals"]["Function"]

    assert config["Runtime"] == "provided.al2023"
    assert config["Architectures"] == ["x86_64"]


def test_lambda_memory(template):
    config = template["Globals"]["Function"]

    assert config["MemorySize"] == 256


def test_lambda_timeout(template):
    config = template["Globals"]["Function"]

    assert config["Timeout"] == 30


def test_dynamodb_configuration(resources):
    tables = find_resources(
        resources,
        "AWS::DynamoDB::Table"
    )

    assert len(tables) == 1

    properties = tables[0]["Properties"]

    assert properties["BillingMode"] == "PAY_PER_REQUEST"

    assert properties["KeySchema"] == [
        {
            "AttributeName": "taskId",
            "KeyType": "HASH"
        }
    ]

    assert properties["AttributeDefinitions"] == [
        {"AttributeName": "taskId", "AttributeType": "S"},
        {"AttributeName": "ownerId", "AttributeType": "S"},
    ]
    index = properties["GlobalSecondaryIndexes"][0]
    assert index["IndexName"] == "OwnerTasksIndex"
    assert index["KeySchema"] == [
        {"AttributeName": "ownerId", "KeyType": "HASH"},
        {"AttributeName": "taskId", "KeyType": "RANGE"},
    ]
    assert index["Projection"]["ProjectionType"] == "ALL"


def test_dynamodb_retention(resources):
    tables = find_resources(
        resources,
        "AWS::DynamoDB::Table"
    )

    for table in tables:
        assert table["DeletionPolicy"] == "Retain"
        assert table["UpdateReplacePolicy"] == "Retain"


def test_api_gateway_exists(resources):
    apis = find_resources(
        resources,
        "AWS::Serverless::Api"
    )

    assert len(apis) == 1


def test_api_gateway_authentication(resources):
    apis = find_resources(
        resources,
        "AWS::Serverless::Api"
    )

    for api in apis:
        assert (
            api["Properties"]["Auth"]["DefaultAuthorizer"]
            == "AWS_IAM"
        )


def test_all_api_endpoints(resources):
    expected = {
        ("POST", "/tasks"),
        ("GET", "/tasks"),
        ("GET", "/tasks/{taskId}"),
        ("PUT", "/tasks/{taskId}"),
        ("DELETE", "/tasks/{taskId}"),
        ("GET", "/health")
    }

    actual = set()

    functions = find_resources(
        resources,
        "AWS::Serverless::Function"
    )

    for function in functions:
        events = function["Properties"].get(
            "Events", {}
        )

        for event in events.values():
            if event["Type"] == "Api":
                properties = event["Properties"]

                actual.add((
                    properties["Method"].upper(),
                    properties["Path"]
                ))

    assert actual == expected


def test_eventbridge_bus(resources):
    buses = find_resources(
        resources,
        "AWS::Events::EventBus"
    )

    assert len(buses) == 1


def test_eventbridge_event_pattern(resources):
    rules = find_resources(
        resources,
        "AWS::Events::Rule"
    )

    assert len(rules) == 1

    pattern = rules[0]["Properties"]["EventPattern"]

    assert pattern["source"] == ["task.manager"]

    assert set(pattern["detail-type"]) == {
        "TaskCreated",
        "TaskUpdated",
        "TaskCompleted",
        "TaskDeleted"
    }


def test_s3_bucket_exists(resources):
    buckets = find_resources(
        resources,
        "AWS::S3::Bucket"
    )

    assert len(buckets) == 1


def test_cloudwatch_log_groups(resources):
    groups = find_resources(
        resources,
        "AWS::Logs::LogGroup"
    )

    assert len(groups) >= 3


def test_cloudwatch_alarms(resources):
    alarms = find_resources(
        resources,
        "AWS::CloudWatch::Alarm"
    )

    assert len(alarms) >= 5


def test_cloudwatch_dashboard(resources):
    dashboards = find_resources(
        resources,
        "AWS::CloudWatch::Dashboard"
    )

    assert len(dashboards) == 1


def test_dynamodb_import_template():
    data = json.loads(
        IMPORT_TEMPLATE.read_text()
    )

    assert len(data["Resources"]) == 1
    assert "Outputs" not in data

    table = data["Resources"]["TasksTable"]

    assert table["Type"] == "AWS::DynamoDB::Table"
    assert table["Properties"]["TableName"] == "Tasks"
    assert table["DeletionPolicy"] == "Retain"
    assert table["UpdateReplacePolicy"] == "Retain"


def test_dynamodb_import_mapping():
    data = json.loads(
        IMPORT_MAPPING.read_text()
    )

    assert len(data) == 1

    assert data[0]["LogicalResourceId"] == "TasksTable"

    assert data[0]["ResourceType"] == (
        "AWS::DynamoDB::Table"
    )

    assert data[0]["ResourceIdentifier"] == {
        "TableName": "Tasks"
    }
