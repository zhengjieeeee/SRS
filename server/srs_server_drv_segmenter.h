#pragma once

#include <string>

#include "srs_kernel_error.h"
#include "srs_kernel_packet.h"
#include "srs_kernel_flv.h"
#include "srs_kernel_mp4.h" 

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
    srs_error_t init(const std::string& file_path) override;

    srs_error_t write_metadata(SrsMediaPacket* metadata) override;

    srs_error_t write_audio(SrsMediaPacket* audio) override;

    srs_error_t write_video(SrsMediaPacket* video) override;

private:
    SrsFlvTransmuxer _transmux; 
    std::shared_ptr<ISrsFileWriter> _writer;
}; 

class SrsMp4Segmenter : public ISrsDvrSegmenter
{
public:
    srs_error_t init(const std::string& file_path) override;

    srs_error_t write_metadata(SrsMediaPacket* metadata) override;

    srs_error_t write_audio(SrsMediaPacket* audio) override;

    srs_error_t write_video(SrsMediaPacket* video) override;

private:
    SrsMp4Transmuxer _transmux;
    std::shared_ptr<ISrsFileWriter> _writer;
};