#pragma once

#include <memory>

#include "srs_core_config.h"

class SrsServer
{
public:
    SrsServer();
    ~SrsServer();


private:
    std::unique_ptr<SrsConfigManager> _config_manager;
};