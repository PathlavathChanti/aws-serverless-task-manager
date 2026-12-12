#pragma once

#include <aws/s3/S3Client.h>
#include <nlohmann/json.hpp>
#include <string>

class AuditService {
public:
    AuditService(
        const std::string& bucketName,
        const std::string& prefix,
        const std::string& region
    );

    std::string storeAuditRecord(
        const nlohmann::json& record
    );

private:
    std::string bucketName_;
    std::string prefix_;
    Aws::S3::S3Client client_;
};
