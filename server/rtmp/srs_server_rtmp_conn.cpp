#include <cinttypes>

#include "srs_core_util.h"
#include "srs_protocol_log.h"
#include "srs_server_rtmp_conn.h"

SrsRtmpConn::SrsRtmpConn(std::shared_ptr<ISrsProtocolReadWriter> io)
    : _id(generate_id(4))
    , _coro(nullptr)
    , _rtmp(std::make_unique<SrsRtmpServer>(io))
    , _stream_id(0)
    , _msg_count(0)
    , _video_count(0)
    , _audio_count(0)
    , _msg_for_yield(0)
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

    if ((err = _rtmp->simple_hand_shake()) != SRS_SUCCESS) {
        LOG_ERROR_PROTOCOL("simple handshake failed, coro id:%s, desc:%s", _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
        return;
    }

    SrsRtmpConnType type = SrsRtmpConnType::Unknown;
    std::string stream_key = "";
    if ((err = _rtmp->identify_client(type, stream_key, _stream_id)) != SRS_SUCCESS) {
        LOG_ERROR_PROTOCOL("identify client failed, coro id:%s, desc:%s", _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
        return;
    }

    if (stream_key.empty()) {
        LOG_ERROR_PROTOCOL("stream key is empty, coro id:%s", _coro->get_id().c_str());
        return;
    }

    if ((err = _global_source_manager->fetch_or_create(stream_key, _source)) != SRS_SUCCESS) {
        LOG_ERROR_PROTOCOL("fetch or create source failed, coro id:%s, stream_key:%s, desc:%s", _coro->get_id().c_str(), stream_key.c_str(), SrsError::desc_all(err).c_str());
        return;
    }

    if (type == SrsRtmpConnType::Publish) {
        publish_loop();
    } else if (type == SrsRtmpConnType::Play) {
        play_loop();
    } else {
        LOG_ERROR_PROTOCOL("unknown client type, coro id:%s", _coro->get_id().c_str());
    }

    LOG_INFO_PROTOCOL("rtmp connection finished, coro id:%s", _coro->get_id().c_str());
}

void SrsRtmpConn::publish_loop()
{
    LOG_INFO_PROTOCOL("start publish loop, coro id:%s", _coro->get_id().c_str());

    srs_error_t err = SRS_SUCCESS;

    while (true) {
        if ((err = _coro->pull()) != SRS_SUCCESS) {
            LOG_TRACE_PROTOCOL("interrupt, coro id:%s, desc:%s",
                               _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            break;
        }

        SrsRtmpCommonMessage* pkt = nullptr;
        if ((err = _rtmp->recv_message(&pkt)) != SRS_SUCCESS) {
            LOG_ERROR_PROTOCOL("receive message failed, coro id:%s, desc:%s",
                               _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            break;
        }

        if ((err = consume(pkt)) != SRS_SUCCESS) {
            LOG_ERROR_PROTOCOL("consume message failed, coro id:%s, desc:%s",
                               _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            break;
        }

        delete pkt;
    }

    LOG_DEBUG_PROTOCOL("publish loop finished, coro id:%s", _coro->get_id().c_str());
}

void SrsRtmpConn::play_loop()
{
    LOG_INFO_PROTOCOL("start play loop, coro id:%s", _coro->get_id().c_str());

    srs_error_t err = SRS_SUCCESS;

    std::vector<SrsMediaPacket*> msgs;
    if ((err = _source->create_consumer(_consumer)) != SRS_SUCCESS) {
        LOG_ERROR_PROTOCOL("create consumer failed, coro id:%s, desc:%s", _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
        return;
    }

    while (true) {
        if ((err = _coro->pull()) != SRS_SUCCESS) {
            LOG_TRACE_PROTOCOL("interrupt, coro id:%s, desc:%s",
                               _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            break;
        }

        if ((err = _consumer->dump_packets(msgs, 15)) != SRS_SUCCESS) {
            LOG_ERROR_PROTOCOL("dump packets failed, coro id:%s, desc:%s",
                               _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            break;
        }

        if (msgs.empty()) {

        }

        if ((err = _rtmp->send_and_free_messages(msgs, _stream_id)) != SRS_SUCCESS) {
            LOG_ERROR_PROTOCOL("send messages failed, coro id:%s, desc:%s",
                               _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            break;
        }
    }

    LOG_DEBUG_PROTOCOL("play loop finished, coro id:%s", _coro->get_id().c_str());
}

srs_error_t SrsRtmpConn::start()
{
    srs_error_t err = SRS_SUCCESS;

    _coro = std::make_unique<SrsCoroutine>("rtmp-conn");
    if ((err = _coro->start(std::bind(&SrsRtmpConn::loop, this))) != SRS_SUCCESS) {
        return srs_error_wrap(err, COROUTINE_START_FAILED, "start coroutine failed");
    }

    return err;
}

srs_error_t SrsRtmpConn::consume(SrsRtmpCommonMessage* pkt)
{
    srs_error_t err = SRS_SUCCESS;

    if (pkt->_header.is_video()) {
        _video_count++;
    } else if (pkt->_header.is_audio()) {
        _audio_count++;
    }

    LOG_DEBUG_PROTOCOL("consume message, type=%d, size=%d, payload_length=%d, timestamp=%" PRId64
                       ", msg_count=%" PRId64 ", video_count=%" PRId64 ", audio_count=%" PRId64,
        pkt->_header._message_type, pkt->size(), pkt->_header._payload_length, pkt->_header._timestamp,
        ++_msg_count, _video_count, _audio_count);

    if ((err = handle_message(pkt)) != SRS_SUCCESS) {
        return srs_error_wrap(err, RTMP_ENCODE_ERROR, "handle message failed");
    }

    if (++_msg_for_yield >= 15) {
        _msg_for_yield = 0;
        _coro->yeild();
    }

    return err;
}

// todo
srs_error_t SrsRtmpConn::handle_message(SrsRtmpCommonMessage* pkt)
{
    srs_error_t err = SRS_SUCCESS;

    if (pkt->_header.is_amf0_command() || pkt->_header.is_amf3_command()) {
        SrsRtmpCommand* raw = nullptr;
    }


    if ((err = publish_message(pkt)) != SRS_SUCCESS) {
        return srs_error_wrap(err, RTMP_ENCODE_ERROR, "publish message failed");
    }

    return err;
}

srs_error_t SrsRtmpConn::publish_message(SrsRtmpCommonMessage* pkt)
{
    srs_error_t err = SRS_SUCCESS;


    return err;
}