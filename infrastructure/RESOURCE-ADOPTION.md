# Existing AWS Resource Adoption

## Objective

Bring existing AWS resources under Infrastructure as Code
management without unnecessarily recreating resources or
interrupting the application.

## Imported Resource

- Service: Amazon DynamoDB
- Physical table name: Tasks
- Logical resource ID: TasksTable
- CloudFormation stack: task-manager-existing-stack
- Region: ap-south-1
- Import status: IMPORT_COMPLETE

## Data Protection

- Pre-import on-demand backup
- DeletionPolicy: Retain
- UpdateReplacePolicy: Retain
- Existing table identity preserved

## Infrastructure Templates

templates/template.yaml:
  Complete SAM template for a separate environment.

templates/existing-resources.yaml:
  Reference template for existing infrastructure.

imports/dynamodb-import.json:
  Native CloudFormation template used for DynamoDB adoption.

imports/dynamodb-resources.json:
  Resource identifier mapping for the import operation.

## Security

Temporary deployment permissions should be removed after
successful resource adoption.

Application execution roles remain separate from
infrastructure management permissions.

## Verification Requirements

- CloudFormation stack IMPORT_COMPLETE
- DynamoDB table ACTIVE
- Drift detection IN_SYNC
- REST API CRUD tests successful
- EventBridge event delivery verified
- S3 audit records verified
- CloudWatch logs inspected

## Limitations

Only the existing DynamoDB table has been imported.

Other manually provisioned resources are not managed
by the existing CloudFormation stack.

The complete SAM template is intended for a separate
environment and must not be deployed over existing
resources without a reviewed migration strategy.
