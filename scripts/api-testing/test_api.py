from api_client import api_request


def verify(condition, message):
    if not condition:
        raise RuntimeError(message)


def expect_status(actual, expected):
    verify(
        actual == expected,
        f"Expected HTTP {expected}, received {actual}"
    )


def expect_event(result):
    verify(
        result.get("eventPublished") is True,
        "EventBridge publishing failed"
    )


def run_tests():
    task_id = None
    deleted = False

    print("=" * 60)
    print("AWS SERVERLESS TASK MANAGER - API TESTS")
    print("=" * 60)

    try:
        print("\n[1/8] HEALTH CHECK")
        status, result = api_request("GET", "/health")
        expect_status(status, 200)
        print("[PASS] Health check")

        print("\n[2/8] CREATE TASK")
        status, result = api_request(
            "POST",
            "/tasks",
            {
                "title": "Automated API Test",
                "description": "Testing authenticated REST API",
                "priority": "HIGH"
            }
        )
        expect_status(status, 201)
        task_id = result["task"]["taskId"]
        expect_event(result)
        print("Generated taskId:", task_id)
        print("[PASS] Create task")

        print("\n[3/8] LIST TASKS")
        status, result = api_request("GET", "/tasks")
        expect_status(status, 200)
        print("[PASS] List tasks")

        print("\n[4/8] GET TASK")
        status, result = api_request(
            "GET", f"/tasks/{task_id}"
        )
        expect_status(status, 200)
        verify(
            result["task"]["taskId"] == task_id,
            "Incorrect task returned"
        )
        print("[PASS] Retrieve task")

        print("\n[5/8] UPDATE TASK")
        status, result = api_request(
            "PUT",
            f"/tasks/{task_id}",
            {
                "title": "AWS API Testing Successful",
                "description": "Updated using authenticated API",
                "priority": "HIGH",
                "status": "IN_PROGRESS"
            }
        )
        expect_status(status, 200)
        expect_event(result)

        status, result = api_request(
            "GET", f"/tasks/{task_id}"
        )
        expect_status(status, 200)
        verify(
            result["task"]["status"] == "IN_PROGRESS",
            "Task update failed"
        )
        print("[PASS] Update task")

        print("\n[6/8] COMPLETE TASK")
        status, result = api_request(
            "PUT",
            f"/tasks/{task_id}",
            {"status": "COMPLETED"}
        )
        expect_status(status, 200)
        expect_event(result)

        status, result = api_request(
            "GET", f"/tasks/{task_id}"
        )
        expect_status(status, 200)
        verify(
            result["task"]["status"] == "COMPLETED",
            "Task completion failed"
        )
        print("[PASS] Complete task")

        print("\n[7/8] DELETE TASK")
        status, result = api_request(
            "DELETE", f"/tasks/{task_id}"
        )
        expect_status(status, 200)
        deleted = True
        expect_event(result)
        print("[PASS] Delete task")

        print("\n[8/8] VERIFY DELETION")
        status, result = api_request(
            "GET", f"/tasks/{task_id}"
        )
        expect_status(status, 404)
        print("[PASS] Deleted task not found")

        print("\n" + "=" * 60)
        print("ALL 8 API TESTS PASSED")
        print("TEST TASK ID:", task_id)
        print("=" * 60)

    finally:
        if task_id and not deleted:
            print("\nAttempting test task cleanup...")
            try:
                status, _ = api_request(
                    "DELETE", f"/tasks/{task_id}"
                )
                if status not in (200, 404):
                    print("Cleanup failed. HTTP:", status)
            except Exception as error:
                print("Cleanup failed:", error)


if __name__ == "__main__":
    run_tests()
