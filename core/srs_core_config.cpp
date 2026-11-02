#include "srs_core_config.h"

std::shared_ptr<SrsConfigManager> _global_config_manager = std::make_shared<SrsConfigManager>();

srs_error_t SrsConfigManager::load(const std::string& path)
{
    srs_error_t err = SRS_SUCCESS;

    try {
        _config = toml::parse_file(path);
    }
    catch(const toml::parse_error& e) {
        return srs_error_new(PARSE_FAILED, "", "SrsConfigManager toml parse the path failed, err:%s", e.what());
    }
    
    return err;
}

void SrsConfigManager::get_tables(std::vector<std::string>& table_name)
{
    table_name.clear();

    for (auto&& [name, node] : _config) {
        if (node.is_table()) {
            table_name.emplace_back(name);
        }
    }
}