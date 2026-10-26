#pragma once

#include <string>

#include "3rdparty/tomlplusplus/include/toml++/toml.hpp"

class SrsConfigManager
{
public:
    SrsConfigManager() = default;
    ~SrsConfigManager() = default;

    bool load(const std::string& path);

    template <typename T>
    T get(const std::string&path, T default_value  = T{})
    {
        return _config.at_path(path).value_or(default_value);
    }

private:
    std::string _path;
    toml::table _config;
};