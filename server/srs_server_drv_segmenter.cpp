#include "srs_server_drv_segmenter.h"

srs_error_t SrsFlvSegmenter::init(const std::string& file_path) 
{
    srs_error_t err = SRS_SUCCESS;

    _writer = std::make_shared<SrsFileWriter>();
    if ((err = _writer->open(file_path)) != SRS_SUCCESS) {
        return srs_error_wrap(err, OPEN_FAILED, "open file failed:%s", file_path.c_str());
    }
    
    return err;
}

srs_error_t SrsFlvSegmenter::write_metadata(SrsMediaPacket* metadata) 
{

}

srs_error_t SrsFlvSegmenter::write_audio(SrsMediaPacket* audio) 
{

}

srs_error_t SrsFlvSegmenter::write_video(SrsMediaPacket* video) 
{

}

srs_error_t SrsMp4Segmenter::init(const std::string& file_path)
{
    srs_error_t err = SRS_SUCCESS;

    _writer = std::make_shared<SrsFileWriter>();
    if ((err = _writer->open(file_path)) != SRS_SUCCESS) {
        return srs_error_wrap(err, OPEN_FAILED, "open file failed:%s", file_path.c_str());
    }

    if ((err = _transmux.init(_writer)) != SRS_SUCCESS) {
        return srs_error_wrap(err, INIT_FAILED, "init mp4 transmux failed");
    }

    return err;
}

srs_error_t SrsMp4Segmenter::write_metadata(SrsMediaPacket* metadata)
{

}

srs_error_t SrsMp4Segmenter::write_audio(SrsMediaPacket* audio)
{

}

srs_error_t SrsMp4Segmenter::write_video(SrsMediaPacket* video)
{

}