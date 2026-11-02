#pragma once

#include <string>
#include <vector>
#include <memory>

#include "3rdparty/tomlplusplus/include/toml++/toml.hpp"

#include "srs_kernel_error.h"

class SrsConfigManager
{
public:
    SrsConfigManager() = default;
    ~SrsConfigManager() = default;

    srs_error_t load(const std::string& path);

    template <typename T>
    T get(const std::string&path, T default_value  = T{})
    {
        return _config.at_path(path).value_or(default_value);
    }

    void get_tables(std::vector<std::string>& table_name);

private:
    std::string _path;
    toml::table _config;
};

extern std::shared_ptr<SrsConfigManager> _global_config_manager;