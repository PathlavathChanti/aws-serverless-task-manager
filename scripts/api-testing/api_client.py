
import json
import os
import boto3

from urllib.request import Request, urlopen
from urllib.error import HTTPError
from botocore.awsrequest import AWSRequest
from botocore.auth import SigV4Auth


REGION = "ap-south-1"
PROFILE = "task-manager"

BASE_URL = os.getenv(
    "TASK_MANAGER_API_URL",
    "https://6sgu8l79tf.execute-api.ap-south-1.amazonaws.com/dev"
).rstrip("/")

session = boto3.Session(
    profile_name=PROFILE,
    region_name=REGION
)


def api_request(method, path, payload=None):

    url = BASE_URL + path

    credentials = session.get_credentials()

    if credentials is None:
        raise RuntimeError("AWS credentials unavailable")

    credentials = credentials.get_frozen_credentials()

    body = (
        json.dumps(payload).encode("utf-8")
        if payload is not None
        else None
    )

    headers = {
        "Content-Type": "application/json"
    }

    aws_request = AWSRequest(
        method=method,
        url=url,
        data=body,
        headers=headers
    )

    SigV4Auth(
        credentials,
        "execute-api",
        REGION
    ).add_auth(aws_request)

    request = Request(
        url=url,
        data=body,
        headers=dict(aws_request.headers.items()),
        method=method
    )

    try:
        with urlopen(request, timeout=40) as response:
            status = response.status
            raw_body = response.read().decode("utf-8")

    except HTTPError as error:
        status = error.code
        raw_body = error.read().decode("utf-8")

    try:
        result = json.loads(raw_body)
    except json.JSONDecodeError:
        result = {"raw": raw_body}

    print(f"\n{method} {path}")
    print(f"HTTP Status: {status}")
    print(json.dumps(result, indent=4))

    return status, result


if __name__ == "__main__":
    status, result = api_request("GET", "/health")

    if status != 200:
        raise SystemExit("Health check failed")

    print("\nAuthenticated health check successful!")
