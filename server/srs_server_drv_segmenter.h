#pragma once

#include <string>

#include "srs_kernel_error.h"
#include "srs_kernel_packet.h"
#include "srs_kernel_flv.h"
#include "srs_kernel_mp4.h"
#include "srs_server_drv_config.h"

class ISrsDvrSegmenter
{
public:
    ISrsDvrSegmenter() = default;
    virtual ~ISrsDvrSegmenter() = default;

    virtual srs_error_t init(SrsDvrConfig& config) = 0;
    virtual srs_error_t write_metadata(SrsMediaPacket* metadata) = 0;
    virtual srs_error_t write_audio(SrsMediaPacket* audio) = 0;
    virtual srs_error_t write_video(SrsMediaPacket* video) = 0;
};

class SrsFlvSegmenter : public ISrsDvrSegmenter
{
public:
    srs_error_t init(SrsDvrConfig& config) override;

    srs_error_t write_metadata(SrsMediaPacket* metadata) override;

    srs_error_t write_audio(SrsMediaPacket* audio) override;

    srs_error_t write_video(SrsMediaPacket* video) override;

private:
    SrsDvrConfig _config;
    SrsFlvTransmuxer _transmux; 
    std::shared_ptr<ISrsFileWriter> _writer;
}; 

class SrsFMp4Segmenter : public ISrsDvrSegmenter
{
public:
    srs_error_t init(SrsDvrConfig& config) override;

    srs_error_t write_metadata(SrsMediaPacket* metadata) override;

    srs_error_t write_audio(SrsMediaPacket* audio) override;

    srs_error_t write_video(SrsMediaPacket* video) override;

private:
    SrsDvrConfig _config;
    SrsFMp4Transmuxer _transmux;
    std::shared_ptr<ISrsFileWriter> _writer;
};