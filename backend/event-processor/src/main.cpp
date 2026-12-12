#include <aws/core/Aws.h>
#include <aws/lambda-runtime/runtime.h>
#include <nlohmann/json.hpp>

#include "audit_service.hpp"
#include "audit_record.hpp"
#include "config.hpp"
#include "logger.hpp"

#include <stdexcept>
#include <string>

using namespace aws::lambda_runtime;
using json = nlohmann::json;

invocation_response handler(
    const invocation_request& request,
    AuditService& service
) {
    try {
        logger::info(
            "Event Processor received an event"
        );

        json event = json::parse(request.payload);

        json record = audit::createRecord(event);

        std::string objectKey =
            service.storeAuditRecord(record);

        json result = {
            {"success", true},
            {"message", "Audit record stored"},
            {"eventId", record["eventId"]},
            {"taskId", record["taskId"]},
            {"objectKey", objectKey}
        };

        return invocation_response::success(
            result.dump(),
            "application/json"
        );

    } catch (const std::exception& error) {

        logger::error(error.what());

        return invocation_response::failure(
            "Audit processing failed",
            "AuditProcessingError"
        );
    }
}

int main() {

    Aws::SDKOptions options;
    Aws::InitAPI(options);

    int exitCode = 0;

    {
        try {

            AuditService service(
                config::required("AUDIT_BUCKET"),
                config::get(
                    "AUDIT_PREFIX",
                    "audit-logs/"
                ),
                config::get(
                    "AWS_REGION",
                    "ap-south-1"
                )
            );

            logger::info(
                "Event Processor Lambda initialized"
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
