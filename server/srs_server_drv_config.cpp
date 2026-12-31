#include "srs_server_drv_config.h"

#include "srs_core_config.h"

void SrsDvrConfigLoader::load_drv_config(SrsDvrConfig& config)
{
    config.enabled = _global_config_manager->get("dvr.enable", config.enabled);
    config.path = _global_config_manager->get("dvr.path", config.path);
    config.duration = _global_config_manager->get("dvr.duration", config.duration);
    config.wait_keyframe = _global_config_manager->get("dvr.wait_keyframe", config.wait_keyframe);

    std::string plan = _global_config_manager->get("dvr.plan", "session");
    config.plan = plan == "segment" ? SrsDvrPlan::Segment : SrsDvrPlan::Session;

    std::string format = _global_config_manager->get("dvr.format", "flv");
    if (format == "mp4") {
        config.format = SrsDvrFormat::MP4;
    } else if (format == "fmp4") {
        config.format = SrsDvrFormat::FMP4;
    } else {
        config.format = SrsDvrFormat::FLV;
    }
}
