#pragma once

#include <string>

#include "srs_kernel_error.h"
#include "srs_kernel_packet.h"
#include 
class ISrsDvrSegmenter
{
public:
    ISrsDvrSegmenter() = default;
    virtual ~ISrsDvrSegmenter() = default;

    virtual srs_error_t init(const std::string& file_path);
    virtual srs_error_t write_metadata(SrsMediaPacket* metadata) = 0;
    virtual srs_error_t write_audio(SrsMediaPacket* audio) = 0;
    virtual srs_error_t write_video(SrsMediaPacket* video) = 0;
};

class SrsFlvSegmenter : public ISrsDvrSegmenter
{
public:

};