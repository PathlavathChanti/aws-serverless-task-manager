#include <aws/core/Aws.h>
#include <aws/lambda-runtime/runtime.h>

#include <nlohmann/json.hpp>

#include "config.hpp"
#include "logger.hpp"
#include "response.hpp"
#include "utils.hpp"
#include "dynamodb_service.hpp"
#include "event_service.hpp"
#include "task_service.hpp"
#include "task_identity.hpp"

#include <stdexcept>
#include <string>

using namespace aws::lambda_runtime;
using json = nlohmann::json;

json parseBody(const json& event) {

    if (event.value("isBase64Encoded", false)) {
        throw std::invalid_argument(
            "Base64 request bodies are not supported"
        );
    }

    if (!event.contains("body") ||
        event["body"].is_null()) {

        throw std::invalid_argument(
            "Request body is required"
        );
    }

    if (event["body"].is_string()) {
        return json::parse(
            event["body"].get<std::string>()
        );
    }

    if (event["body"].is_object()) {
        return event["body"];
    }

    throw std::invalid_argument(
        "Invalid request body"
    );
}

std::string getTaskId(const json& event) {

    if (event.contains("pathParameters") &&
        event["pathParameters"].is_object()) {

        return event["pathParameters"].value(
            "taskId", ""
        );
    }

    return "";
}

invocation_response makeLambdaResponse(
    const json& result
) {
    return invocation_response::success(
        result.dump(),
        "application/json"
    );
}

invocation_response handler(
    const invocation_request& request,
    TaskService& service
) {
    try {
        json event = json::parse(request.payload);

        std::string method =
            event.value("httpMethod", "");

        std::string resource =
            event.value("resource", "");

        logger::info(
            "Request: " + method + " " + resource
        );

        if (method == "GET" &&
            resource == "/health") {

            return makeLambdaResponse(
                response::make(200, {
                    {"success", true},
                    {"status", "healthy"},
                    {"service", "TaskAPIFunction"},
                    {"version", "2.0.0"},
                    {"timestamp",
                        utils::currentTimestamp()}
                })
            );
        }

        const auto owner = task_identity::owner(event, config::get("TASKFLOW_IDENTITY_POOL_ID"));
        if (!owner.has_value()) {
            return makeLambdaResponse(response::error(403, "Authenticated TaskFlow identity required"));
        }

        if (resource == "/tasks") {

            if (method == "POST") {
                return makeLambdaResponse(
                    service.createTask(
                        parseBody(event), *owner
                    )
                );
            }

            if (method == "GET") {
                return makeLambdaResponse(
                    service.listTasks(*owner, event.contains("queryStringParameters")
                        ? task_identity::field(event["queryStringParameters"], "cursor") : "")
                );
            }

            return makeLambdaResponse(
                response::error(
                    405, "Method not allowed"
                )
            );
        }

        if (resource == "/tasks/{taskId}") {

            std::string taskId =
                getTaskId(event);

            if (taskId.empty()) {
                return makeLambdaResponse(
                    response::error(
                        400, "taskId is required"
                    )
                );
            }

            if (method == "GET") {
                return makeLambdaResponse(
                    service.getTask(taskId, *owner)
                );
            }

            if (method == "PUT") {
                return makeLambdaResponse(
                    service.updateTask(
                        taskId,
                        parseBody(event), *owner
                    )
                );
            }

            if (method == "DELETE") {
                return makeLambdaResponse(
                    service.deleteTask(taskId, *owner)
                );
            }

            return makeLambdaResponse(
                response::error(
                    405, "Method not allowed"
                )
            );
        }

        return makeLambdaResponse(
            response::error(
                404, "Endpoint not found"
            )
        );

    } catch (const json::exception&) {

        return makeLambdaResponse(
            response::error(
                400, "Invalid JSON request"
            )
        );

    } catch (const std::invalid_argument& error) {

        return makeLambdaResponse(
            response::error(
                400, error.what()
            )
        );

    } catch (const std::exception& error) {

        logger::error(error.what());

        return makeLambdaResponse(
            response::error(
                500, "Internal server error"
            )
        );
    }
}

int main() {

    Aws::SDKOptions options;
    Aws::InitAPI(options);

    int exitCode = 0;

    {
        try {
            std::string region =
                config::get(
                    "AWS_REGION",
                    "ap-south-1"
                );

            DynamoDBService database(
                config::required("TASKS_TABLE"),
                region
            );

            EventService events(
                config::required("EVENT_BUS_NAME"),
                region
            );

            TaskService service(
                database,
                events
            );

            logger::info(
                "Task API Lambda initialized"
            );

            run_handler(
                [&service](
                    const invocation_request& request
                ) {
                    return handler(request, service);
                }
            );

        } catch (const std::exception& error) {

            logger::error(error.what());
            exitCode = 1;
        }
    }

    Aws::ShutdownAPI(options);

    return exitCode;
}
