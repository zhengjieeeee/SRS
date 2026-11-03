#include "srs_server_rtmp_conn.h"
#include "srs_protocol_log.h"
#include "srs_core_ulit.h"

SrsRtmpConn::SrsRtmpConn(std::shared_ptr<ISrsProtocolReadWriter> io)
    : _id(generate_id(4))
    , _coro(nullptr)
    , _rtmp(std::make_unique<SrsRtmpServer>(io))
{

}

SrsRtmpConn::~SrsRtmpConn()
{

}

void SrsRtmpConn::stop(const std::string& reason)
{
    if (_coro) {
        _coro->stop(reason);
    }
}

const std::string& SrsRtmpConn::get_id()
{
    return _id;
}

const std::string& SrsRtmpConn::desc()
{
    return _id;
}

void SrsRtmpConn::loop()
{
    srs_error_t err = SRS_SUCCESS;

    err = _rtmp->simple_hand_shake();
    if (err != SRS_SUCCESS) {
        LOG_TRACE_PROTOCOL("SrsRtmpConn simple_hand_shake failed, coro id:%s, desc:%s", _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
        return;
    }

    LOG_TRACE_PROTOCOL("SrsRtmpConn loop start, coro id:%s", _coro->get_id().c_str());
    
    while (true) {
        err = _coro->pull();
        if (err != SRS_SUCCESS) {
            LOG_TRACE_PROTOCOL("SrsRtmpConn loop interrupt, coro id:%s, desc:%s", 
                               _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            break;
        }

        SrsMediaPacket* pkt = nullptr;
        err = _rtmp->recv_message(pkt);
        if (err != SRS_SUCCESS) {
            LOG_ERROR_PROTOCOL("SrsRtmpConn recv message failed, coro id:%s, desc:%s",
                               _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            
            break;
        }

        if (pkt->_type == SRS_MEDIA_TYPE_VIDEO) {
            if (_source) {
                _source->on_video(pkt, pkt->is_sequence_header());
            }
        } else if (pkt->_type == SRS_MEDIA_TYPE_AUDIO) {
            if (_source) {
                _source->on_audio(pkt);
            }
        } else if (pkt->_type == SRS_MEDIA_TYPE_METADATA) {
            if (_source) {
                _source->on_metadata(pkt);
            }
        }

        delete pkt;
    }

    LOG_TRACE_PROTOCOL("SrsRtmpConn loop stop, coro id:%s", _coro->get_id().c_str());
}

srs_error_t SrsRtmpConn::start()
{
    srs_error_t err = SRS_SUCCESS;

    _coro = std::make_unique<SrsCoroutine>("rtmp-conn");
    if ((err = _coro->start(std::bind(&SrsRtmpConn::loop, this))) != SRS_SUCCESS) {
        return srs_error_wrap(err, COROUTINE_START_FAILED, "", "SrsRtmpConn start failed");
    }

    return err;
}