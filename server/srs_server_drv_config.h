#pragma once

#include <string>

enum class SrsDvrPlan
{
    Session,
    Segment
};

enum class SrsDvrFormat
{
    FLV,
    MP4,
    FMP4
};

struct SrsDvrConfig
{
    bool enabled = false;
    std::string path = "/drv";
    SrsDvrPlan plan = SrsDvrPlan::Session;
    int duration = 30;
    bool wait_keyframe = true;
    SrsDvrFormat format = SrsDvrFormat::FLV;
};

class SrsDvrConfigLoader
{
public:
    static void load_drv_config(SrsDvrConfig& config);
};
