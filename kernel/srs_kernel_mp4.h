#pragma once

#include <memory>

#include "srs_kernel_error.h"
#include "srs_kernel_file.h"

class SrsMp4Transmuxer
{
public:
    srs_error_t init(std::shared_ptr<ISrsFileWriter> writer);
    
    srs_error_t write_metadata(SrsMediaPacket* metadata);

    srs_error_t write_audio(SrsMediaPacket* audio);

    srs_error_t write_video(SrsMediaPacket* video);

    srs_error_t flush();

private:
    std::shared_ptr<ISrsFileWriter> _writer;
};

class SrsFMp4Transmuxer
{
public:
    srs_error_t init(std::shared_ptr<ISrsFileWriter> writer);
    
    srs_error_t write_metadata(SrsMediaPacket* metadata);

    srs_error_t write_audio(SrsMediaPacket* audio);

    srs_error_t write_video(SrsMediaPacket* video);

    srs_error_t flush();
    
private:
    std::shared_ptr<ISrsFileWriter> _writer;
};