#pragma once

#include <memory>

#include "srs_core_config.h"
#include "srs_kernel_resource.h"

class SrsServer
{
public:
    SrsServer();
    ~SrsServer();

    srs_error_t load_config(const std::string& path);

    srs_error_t start();

private:
    std::unique_ptr<SrsConfigManager> _config_manager;
    std::unique_ptr<SrsResourceManager> _resource_manager;
};