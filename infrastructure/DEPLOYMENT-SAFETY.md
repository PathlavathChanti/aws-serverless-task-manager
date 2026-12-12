# Infrastructure Deployment Safety

## Existing Environment

The current application was provisioned manually
in AWS ap-south-1.

Existing application resources must be preserved.

## Deployment Rules

1. Never deploy using the AWS root account.
2. Validate SAM and CloudFormation templates.
3. Verify Lambda package checksums.
4. Inspect resource names before deployment.
5. Review IAM permissions.
6. Review CloudFormation change sets.
7. Do not execute unapproved change sets.
8. Protect DynamoDB and S3 data.
9. Review resource import support before adoption.
10. Avoid duplicate infrastructure and unnecessary costs.

## Stateful Resources

DynamoDB and S3 require special protection.

DeletionPolicy and UpdateReplacePolicy should
be reviewed before infrastructure deployment.

## Infrastructure Identities

- task-manager: application developer access.
- task-manager-infra: infrastructure reviewer access.
- Future deployment identity: separately authorized.

## Deployment Strategy

The existing application remains operational.

The SAM template describes a separate environment
and must not be treated as an import-ready template.

Resource adoption requires matching the existing
physical resources and reviewing import support.

## Change Set Approval

Before execution, verify:

- Resource additions
- Resource modifications
- Resource removals
- Resource replacements
- IAM permission changes
- Estimated costs
- Rollback and recovery requirements

Deployment requires explicit approval.
