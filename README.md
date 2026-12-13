

\# TaskFlow — Event-Driven Serverless Task Management System



!\[C++](https://img.shields.io/badge/C++-17-00599C?logo=cplusplus)

!\[AWS](https://img.shields.io/badge/AWS-Serverless-FF9900?logo=amazonwebservices)

!\[React](https://img.shields.io/badge/React-Frontend-61DAFB?logo=react)

!\[TypeScript](https://img.shields.io/badge/TypeScript-3178C6?logo=typescript)

!\[Docker](https://img.shields.io/badge/Docker-Containerized-2496ED?logo=docker)

!\[Terraform](https://img.shields.io/badge/IaC-AWS\_SAM-orange)

!\[GitHub Actions](https://img.shields.io/badge/GitHub\_Actions-CI-2088FF?logo=githubactions)

!\[Vercel](https://img.shields.io/badge/Vercel-Deployed-black?logo=vercel)



\## Overview



TaskFlow is a cloud-native, event-driven task management

application built using C++17, React, TypeScript and AWS

serverless technologies.



The application provides persistent task management,

authenticated API access, asynchronous event processing,

audit logging, infrastructure automation and cloud monitoring.



It operates without dedicated application servers and

does not depend on a locally running development environment.



\## Live Application



https://aws-serverless-task-manager.vercel.app/



Authentication is required. Public self-registration is

restricted for this portfolio demonstration.



\## Key Features



\- Create, retrieve, update and delete tasks.

\- Manage task priorities and completion status.

\- Search and filter tasks.

\- Responsive dashboard with dark and light themes.

\- Persistent storage using Amazon DynamoDB.

\- Secure authentication using Amazon Cognito.

\- AWS Signature Version 4 API authorization.

\- Event-driven task lifecycle processing.

\- Automated audit logging in Amazon S3.

\- Centralized monitoring using Amazon CloudWatch.

\- Automated C++ builds using GitHub Actions.

\- Infrastructure as Code using AWS SAM and CloudFormation.

\- Containerized backend compilation using Docker.



\## System Architecture



```mermaid

flowchart TD

&#x20;   U\[Authenticated User] --> F\[React Frontend - Vercel]



&#x20;   F <--> C\[Amazon Cognito User Pool]

&#x20;   C --> I\[Cognito Identity Pool]

&#x20;   I --> R\[Temporary AWS Credentials]

&#x20;   R --> F



&#x20;   F -->|SigV4 HTTPS Requests| A\[Amazon API Gateway]

&#x20;   A --> L1\[C++ Task API Lambda]

&#x20;   L1 <--> D\[Amazon DynamoDB]

&#x20;   L1 --> E\[Amazon EventBridge]

&#x20;   E --> L2\[C++ Event Processor Lambda]

&#x20;   L2 --> S\[Amazon S3 Audit Logs]



&#x20;   A -.-> CW\[Amazon CloudWatch]

&#x20;   L1 -.-> CW

&#x20;   L2 -.-> CW

```



\## Technology Stack



| Layer | Technology |

|---|---|

| Frontend | React, TypeScript, Vite |

| Backend | C++17 |

| Compute | AWS Lambda |

| API | Amazon API Gateway REST API |

| Database | Amazon DynamoDB |

| Authentication | Amazon Cognito |

| Authorization | IAM and AWS Signature Version 4 |

| Event Processing | Amazon EventBridge |

| Audit Storage | Amazon S3 |

| Monitoring | Amazon CloudWatch |

| Infrastructure | AWS SAM, CloudFormation |

| Build System | CMake, Ninja, Docker |

| Continuous Integration | GitHub Actions |

| Frontend Hosting | Vercel |

| Development Environment | Ubuntu 24.04, WSL2 |



\## API Documentation



| Method | Endpoint | Description |

|---|---|---|

| GET | /health | Application health check |

| POST | /tasks | Create a task |

| GET | /tasks | Retrieve all tasks |

| GET | /tasks/{taskId} | Retrieve a specific task |

| PUT | /tasks/{taskId} | Update an existing task |

| DELETE | /tasks/{taskId} | Delete a task |



All application endpoints require AWS IAM authorization.



\### Create Task Request



```json

{

&#x20; "title": "Complete AWS project",

&#x20; "description": "Build a serverless task manager",

&#x20; "priority": "HIGH"

}

```



\### Update Task Request



```json

{

&#x20; "status": "COMPLETED"

}

```



Supported priorities:



\- LOW

\- MEDIUM

\- HIGH



Supported statuses:



\- PENDING

\- IN\_PROGRESS

\- COMPLETED



\## Event-Driven Processing



The Task API Lambda publishes task lifecycle events

to a custom Amazon EventBridge event bus.



Supported events:



\- TaskCreated

\- TaskUpdated

\- TaskCompleted

\- TaskDeleted



The Event Processor Lambda consumes these events,

generates structured audit records and stores them

in a private Amazon S3 bucket.



```mermaid

sequenceDiagram

&#x20;   participant U as User

&#x20;   participant A as API Gateway

&#x20;   participant L as Task API Lambda

&#x20;   participant D as DynamoDB

&#x20;   participant E as EventBridge

&#x20;   participant P as Event Processor

&#x20;   participant S as S3



&#x20;   U->>A: Create Task

&#x20;   A->>L: Invoke Lambda

&#x20;   L->>D: Save Task

&#x20;   D-->>L: Success

&#x20;   L->>E: Publish TaskCreated

&#x20;   E-->>L: Event Accepted

&#x20;   L-->>A: HTTP 201

&#x20;   A-->>U: Task Created

&#x20;   E->>P: Deliver Event

&#x20;   P->>S: Store Audit Record

```



\## Repository Structure



```text

aws-serverless-task-manager/

├── backend/

│   ├── common/

│   ├── task-api/

│   ├── event-processor/

│   └── CMakeLists.txt

├── frontend/

├── infrastructure/

│   ├── templates/

│   ├── parameters/

│   ├── imports/

│   ├── scripts/

│   └── tests/

├── docker/

├── scripts/

│   ├── api-testing/

│   └── ci/

├── .github/

│   └── workflows/

├── samconfig.toml

└── README.md

```



\## Local Development



\### Prerequisites



\- Git

\- Docker

\- Node.js and npm

\- AWS CLI

\- AWS SAM CLI

\- Ubuntu or WSL2

\- Authorized AWS credentials



\### Clone Repository



```bash

git clone https://github.com/PathlavathChanti/aws-serverless-task-manager.git

cd aws-serverless-task-manager

```



\### Frontend Development



```bash

cd frontend

npm ci

npm run dev

```



Configure the following variables in frontend/.env.local

using your own AWS resource configuration:



```env

VITE\_AWS\_REGION=

VITE\_USER\_POOL\_ID=

VITE\_USER\_POOL\_CLIENT\_ID=

VITE\_IDENTITY\_POOL\_ID=

VITE\_COGNITO\_DOMAIN=

VITE\_API\_URL=

```



Never store AWS access keys, passwords or authentication

tokens in frontend environment variables.



\### Backend Development



The backend uses CMake and a Docker-based Amazon Linux

2023 build environment.



The build process compiles both C++ Lambda functions,

runs offline tests and generates deployment ZIP packages

with SHA-256 checksums.



See docker/ and scripts/ for build configuration.



\## Continuous Integration and Deployment



GitHub Actions automates:



1\. Backend compilation.

2\. Offline application testing.

3\. Infrastructure validation.

4\. Lambda deployment package generation.

5\. SHA-256 integrity verification.

6\. Release manifest generation.

7\. Build artifact publication.



```mermaid

flowchart LR

&#x20;   A\[Git Push] --> B\[GitHub Actions]

&#x20;   B --> C\[Docker Build]

&#x20;   C --> D\[Compile C++]

&#x20;   D --> E\[Automated Tests]

&#x20;   E --> F\[Infrastructure Validation]

&#x20;   F --> G\[ZIP Packages]

&#x20;   G --> H\[Verified Artifacts]

&#x20;   H --> I\[Manual AWS Deployment]

```



The frontend is deployed through Vercel.



An approval-gated AWS deployment workflow has also been

configured. Automated Lambda deployment remains deferred

while GitHub OIDC authentication is being resolved.



The existing backend is deployed manually.



\## Infrastructure as Code



AWS SAM and CloudFormation templates define the serverless

architecture, IAM roles, monitoring and resource configuration.



The existing DynamoDB table has been imported into

CloudFormation management.



The complete SAM template supports a separate infrastructure

deployment and should be reviewed before deployment to avoid

creating duplicate resources.



\## Security



\- Cognito-based authentication.

\- Temporary AWS credentials.

\- IAM-authorized application endpoints.

\- Restricted guest access.

\- Least-privilege application IAM policies.

\- Private S3 audit storage.

\- AES-256 server-side S3 encryption.

\- HTTPS communication.

\- Restricted production CORS origin.

\- Approval-gated backend deployment workflow.

\- No permanent AWS credentials required by the frontend.



\## Monitoring and Cost Optimization



\- CloudWatch logs for API Gateway and Lambda.

\- Seven-day CloudWatch log retention.

\- CloudWatch alarms and monitoring dashboard.

\- DynamoDB on-demand billing.

\- Lambda on-demand execution with 256 MB memory.

\- API Gateway caching disabled.

\- No dedicated EC2, RDS or NAT Gateway resources.



Actual AWS costs depend on usage, account credits,

monitoring, storage and backup configuration.



\## Testing



The project includes:



\- Backend offline tests.

\- Authenticated REST API integration tests.

\- Infrastructure validation tests.

\- Security configuration tests.

\- Deployment artifact integrity tests.

\- Manual frontend functional testing.



\## Known Limitations



\- Automated AWS deployment is pending OIDC resolution.

\- Tasks are shared among authorized demo users.

\- Per-user task isolation is not yet implemented.

\- Database writes and event publication are not atomic.

\- Audit storage is not configured as immutable storage.

\- The existing infrastructure is only partially adopted

&#x20; into CloudFormation management.



\## Future Enhancements



\- Complete GitHub OIDC continuous deployment.

\- Per-user data isolation.

\- DynamoDB Streams or transactional outbox processing.

\- EventBridge dead-letter queue.

\- Improved event processing idempotency.

\- Automated integration and browser testing.

\- Infrastructure drift detection.

\- Multi-environment deployment.



\## Author



\*\*Pathlavath Chanti\*\*



B.Tech Computer Science and Engineering

Lovely Professional University



GitHub: https://github.com/PathlavathChanti

## Technical Project Report

The complete technical report covers system architecture,
implementation, API design, security, testing, DevOps,
cost optimization and future enhancements.

[View Technical Project Report](docs/TaskFlow_Project_Report.pdf)



\## Project Purpose



This project demonstrates practical knowledge of cloud

architecture, C++ backend engineering, serverless computing,

event-driven systems, DevOps, infrastructure automation,

security and application monitoring.



