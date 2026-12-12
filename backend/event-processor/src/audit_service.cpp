#include "audit_service.hpp"
#include "audit_record.hpp"
#include "logger.hpp"

#include <aws/core/client/ClientConfiguration.h>
#include <aws/core/utils/memory/stl/AWSStringStream.h>
#include <aws/s3/model/PutObjectRequest.h>

#include <stdexcept>

namespace {

Aws::Client::ClientConfiguration makeConfig(
    const std::string& region
) {
    Aws::Client::ClientConfiguration config;
    config.region = region.c_str();
    return config;
}

}

AuditService::AuditService(
    const std::string& bucketName,
    const std::string& prefix,
    const std::string& region
)
    : bucketName_(bucketName),
      prefix_(prefix),
      client_(makeConfig(region)) {

    logger::info("S3 audit service initialized");
}

std::string AuditService::storeAuditRecord(
    const nlohmann::json& record
) {
    std::string objectKey =
        audit::createObjectKey(record, prefix_);

    std::string content = record.dump(4);

    auto stream =
        Aws::MakeShared<Aws::StringStream>(
            "AuditRecord"
        );

    *stream << content;

    Aws::S3::Model::PutObjectRequest request;

    request.SetBucket(bucketName_.c_str());
    request.SetKey(objectKey.c_str());
    request.SetContentType("application/json");
    request.SetBody(stream);

    auto outcome = client_.PutObject(request);

    if (!outcome.IsSuccess()) {

        std::string error =
            outcome.GetError().GetMessage().c_str();

        logger::error(
            "S3 upload failed: " + error
        );

        throw std::runtime_error(
            "Failed to store audit record"
        );
    }

    logger::info(
        "Audit record stored: " + objectKey
    );

    return objectKey;
}
