#include "srs_server_drv_segmenter.h"

srs_error_t SrsFlvSegmenter::init(SrsDvrConfig& config) 
{
    _config = config;

    srs_error_t err = SRS_SUCCESS;

    _writer = std::make_shared<SrsDrvWriter>();
    if ((err = _writer->open(_config.path)) != SRS_SUCCESS) {
        return srs_error_wrap(err, OPEN_FAILED, "open file failed:%s", _config.path.c_str());
    }
    
    std::string header;
    if ((err = _transmux.encode_header(true, true, header)) != SRS_SUCCESS) {
        return err;
    }

    ssize_t nwrite = 0;
    return _writer->write_fully(header.data(), header.size(), &nwrite);

    return err;
}

srs_error_t SrsFlvSegmenter::write_metadata(SrsMediaPacket* metadata) 
{
    srs_error_t err = SRS_SUCCESS;

    iovec vec[3];
    int cnt = 0;

    if ((err = _transmux.encode_metadata(metadata, vec, cnt)) != SRS_SUCCESS) {
        return srs_error_wrap(err, FLV_ENCODE_ERROR, "encode metadata failed");
    }

    ssize_t n = 0;
    if ((err = _writer->writev(vec, cnt, &n)) != SRS_SUCCESS) {
        return srs_error_wrap(err, WRITE_FAILED, "write metadata vec failed, n:%d", static_cast<int>(n));
    }

    return err;
}

srs_error_t SrsFlvSegmenter::write_audio(SrsMediaPacket* audio) 
{
    srs_error_t err = SRS_SUCCESS;

    iovec vec[3];
    int cnt = 0;

    if ((err = _transmux.encode_audio(audio, vec, cnt)) != SRS_SUCCESS) {
        return srs_error_wrap(err, FLV_ENCODE_ERROR, "encode audio failed");
    }

    ssize_t n = 0;
    if ((err = _writer->writev(vec, cnt, &n)) != SRS_SUCCESS) {
        return srs_error_wrap(err, WRITE_FAILED, "write audio vec failed, n:%d", static_cast<int>(n));
    }

    return err;
}

srs_error_t SrsFlvSegmenter::write_video(SrsMediaPacket* video) 
{
    srs_error_t err = SRS_SUCCESS;

    iovec vec[3];
    int cnt = 0;

    if ((err = _transmux.encode_video(video, vec, cnt)) != SRS_SUCCESS) {
        return srs_error_wrap(err, FLV_ENCODE_ERROR, "encode video failed");
    }

    ssize_t n = 0;
    if ((err = _writer->writev(vec, cnt, &n)) != SRS_SUCCESS) {
        return srs_error_wrap(err, WRITE_FAILED, "write video vec failed, n:%d", static_cast<int>(n));
    }

    return err;
}

srs_error_t SrsFMp4Segmenter::init(SrsDvrConfig& config)
{
    _config = config;

    srs_error_t err = SRS_SUCCESS;

    _writer = std::make_shared<SrsDrvWriter>();
    if ((err = _writer->open(_config.path)) != SRS_SUCCESS) {
        return srs_error_wrap(err, OPEN_FAILED, "open file failed:%s", _config.path.c_str());
    }

    if ((err = _transmux.init(_writer)) != SRS_SUCCESS) {
        return srs_error_wrap(err, INIT_FAILED, "init mp4 transmux failed");
    }

    return err;
}

srs_error_t SrsFMp4Segmenter::write_metadata(SrsMediaPacket* metadata)
{
    return _transmux.write_metadata(metadata);
}

srs_error_t SrsFMp4Segmenter::write_audio(SrsMediaPacket* audio)
{
    return _transmux.write_audio(audio);
}

srs_error_t SrsFMp4Segmenter::write_video(SrsMediaPacket* video)
{
    return _transmux.write_video(video);
}