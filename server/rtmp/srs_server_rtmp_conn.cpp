#include <cinttypes>

#include "srs_core_util.h"
#include "srs_server_log.h"
#include "srs_server_rtmp_conn.h"

SrsRtmpConn::SrsRtmpConn(std::shared_ptr<ISrsProtocolReadWriter> io)
    : _id(generate_id(4))
    , _coro(nullptr)
    , _recv_coro(nullptr)
    , _rtmp(std::make_unique<SrsRtmpServer>(io))
    , _type(SrsRtmpConnType::Unknown)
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

srs_error_t SrsRtmpConn::start()
{
    srs_error_t err = SRS_SUCCESS;

    _coro = std::make_unique<SrsCoroutine>("rtmp-conn");
    if ((err = _coro->start(std::bind(&SrsRtmpConn::loop, this))) != SRS_SUCCESS) {
        return srs_error_wrap(err, COROUTINE_START_FAILED, "start coroutine failed");
    }

    return err;
}

void SrsRtmpConn::stop(const std::string& reason)
{
    if (_recv_coro) {
        _recv_coro->stop(reason);
    }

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
        if (SrsError::root_error_code(err) == NET_CLOSED) {
            LOG_TRACE_SERVER("client closed during simple handshake, coro id:%s", _coro->get_id().c_str());
        } else {
            LOG_ERROR_SERVER("simple handshake failed, coro id:%s, desc:%s", _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
        }
        _global_resource_manager->remove(this);
        return;
    }

    SrsRtmpConnType type = SrsRtmpConnType::Unknown;
    if ((err = _rtmp->identify_client(type, _stream_key, _stream_id)) != SRS_SUCCESS) {
        if (SrsError::root_error_code(err) == NET_CLOSED) {
            LOG_TRACE_SERVER("client closed during identify, coro id:%s", _coro->get_id().c_str());
        } else {
            LOG_ERROR_SERVER("identify client failed, coro id:%s, desc:%s", _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
        }
        _global_resource_manager->remove(this);
        return;
    }

    _type = type;

    if (_stream_key.empty()) {
        LOG_ERROR_SERVER("stream key is empty, coro id:%s", _coro->get_id().c_str());
        _global_resource_manager->remove(this);
        return;
    }

    if ((err = _global_source_manager->fetch_or_create(_stream_key, _source)) != SRS_SUCCESS) {
        LOG_ERROR_SERVER("fetch or create source failed, coro id:%s, stream_key:%s, desc:%s", _coro->get_id().c_str(), _stream_key.c_str(), SrsError::desc_all(err).c_str());
        _global_resource_manager->remove(this);
        return;
    }

    if (type == SrsRtmpConnType::Publish) {
        SrsDvrConfig config;
        SrsDvrConfigLoader::load_drv_config(config);

        if ((err = _source->on_publish(config, _stream_key)) != SRS_SUCCESS) {
            LOG_ERROR_SERVER("source on_publish failed, coro id:%s, desc:%s", _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            _global_resource_manager->remove(this);
            return;
        }

        recv_loop(_coro.get());
    } else if (type == SrsRtmpConnType::Play) {
        _recv_coro = std::make_unique<SrsCoroutine>("rtmp-recv");
        if ((err = _recv_coro->start(std::bind(&SrsRtmpConn::recv_loop, this, _recv_coro.get()))) != SRS_SUCCESS) {
            LOG_ERROR_SERVER("start receive coroutine failed, coro id:%s, desc:%s", _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            _global_resource_manager->remove(this);
            return;
        }

        play_loop();

        if (_recv_coro->pull() == SRS_SUCCESS) {
            _recv_coro->stop("play loop finished");
        }
    } else {
        LOG_ERROR_SERVER("unknown client type, coro id:%s", _coro->get_id().c_str());
    }

    _global_resource_manager->remove(this);
}

void SrsRtmpConn::recv_loop(SrsCoroutine* coro)
{
    LOG_INFO_SERVER("start rtmp receive loop, coro id:%s", coro->get_id().c_str());

    srs_error_t err = SRS_SUCCESS;

    while (true) {
        if ((err = coro->pull()) != SRS_SUCCESS) {
            LOG_TRACE_SERVER("receive loop interrupt, coro id:%s, desc:%s",
                               coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            break;
        }

        SrsRtmpCommonMessage* pkt = nullptr;
        if ((err = _rtmp->recv_message(&pkt)) != SRS_SUCCESS) {
            if (SrsError::root_error_code(err) == NET_CLOSED) {
                coro->stop("client closed");
                LOG_TRACE_SERVER("client closed during receive, coro id:%s", coro->get_id().c_str());
            } else {
                LOG_ERROR_SERVER("receive message failed, coro id:%s, desc:%s",
                                   coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            }
            if (coro != _coro.get() && _coro->pull() == SRS_SUCCESS) {
                _coro->stop("receive message failed");
            }
            break;
        }

        if ((err = handle_message(pkt, coro)) != SRS_SUCCESS) {
            delete pkt;
            LOG_ERROR_SERVER("handle message failed, coro id:%s, desc:%s",
                               coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            if (coro != _coro.get() && _coro->pull() == SRS_SUCCESS) {
                _coro->stop("handle received message failed");
            }
            break;
        }

        delete pkt;
    }

    LOG_DEBUG_SERVER("rtmp receive loop finished, coro id:%s", coro->get_id().c_str());
}

void SrsRtmpConn::play_loop()
{
    LOG_INFO_SERVER("start rtmp play loop, coro id:%s", _coro->get_id().c_str());

    srs_error_t err = SRS_SUCCESS;

    std::vector<SrsMediaPacket*> msgs;
    if ((err = _source->create_consumer(_consumer)) != SRS_SUCCESS) {
        LOG_ERROR_SERVER("create consumer failed, coro id:%s, desc:%s", _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
        return;
    }

    while (true) {
        if ((err = _coro->pull()) != SRS_SUCCESS) {
            LOG_TRACE_SERVER("play loop interrupt, coro id:%s, desc:%s",
                               _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            break;
        }

        if ((err = _recv_coro->pull()) != SRS_SUCCESS) {
            LOG_TRACE_SERVER("receive coroutine finished, coro id:%s, desc:%s",
                               _recv_coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            break;
        }

        if ((err = _consumer->dump_packets(msgs, 15)) != SRS_SUCCESS) {
            LOG_ERROR_SERVER("dump packets failed, coro id:%s, desc:%s",
                               _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            break;
        }

        if (msgs.empty()) {
            _coro->yeild();
            continue;
        }

        if ((err = _rtmp->send_and_free_messages(msgs, _stream_id)) != SRS_SUCCESS) {
            if (SrsError::root_error_code(err) == NET_CLOSED) {
                _coro->stop("client closed");
                LOG_TRACE_SERVER("client closed during send, coro id:%s", _coro->get_id().c_str());
            } else {
                LOG_ERROR_SERVER("send messages failed, coro id:%s, desc:%s",
                                   _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            }
            break;
        }

        if (++_msg_for_yield >= 15) {
            _msg_for_yield = 0;
            _coro->yeild();
        }

    }

    if (_recv_coro->pull() == SRS_SUCCESS) {
        _recv_coro->stop("play loop finished");
    }

    LOG_DEBUG_SERVER("rtmp play loop finished, coro id:%s", _coro->get_id().c_str());
}

// todo: Handle play control messages and publish commands.
srs_error_t SrsRtmpConn::handle_message(SrsRtmpCommonMessage* pkt, SrsCoroutine* coro)
{
    if (!pkt || !coro) {
        return srs_error_new(NULL_PTR, "message or coroutine is nullptr");
    }

    LOG_DEBUG_SERVER("handle message, type=%d, size=%d, payload_length=%d, timestamp=%" PRId64
                       ", msg_count=%" PRId64 ", video_count=%" PRId64 ", audio_count=%" PRId64,
        pkt->_header._message_type, pkt->size(), pkt->_header._payload_length, pkt->_header._timestamp,
        ++_msg_count, _video_count, _audio_count);

    srs_error_t err = SRS_SUCCESS;

    if (_type == SrsRtmpConnType::Publish) {
        SrsMediaPacket msg;
        pkt->to_msg(&msg);

        if (pkt->_header.is_audio()) {
            err = _source->on_audio(&msg);
            ++_audio_count;
        } else if (pkt->_header.is_video()) {
            bool is_sequence_header = false;
            if (pkt->size() >= 2) {
                const uint8_t* p = reinterpret_cast<const uint8_t*>(pkt->payload());
                is_sequence_header = (p[0] & 0x0f) == 7 && p[1] == 0;
            }

            err = _source->on_video(&msg, is_sequence_header);
            ++_video_count;
        } else if (pkt->_header.is_amf0_data() || pkt->_header.is_amf3_data()) {
            err = _source->on_metadata(&msg);
        }

        if (err != SRS_SUCCESS){
            return srs_error_wrap(err, RTMP_ENCODE_ERROR, "publish message failed, message type:%d", pkt->_header._message_type);
        }

    } else {

    }

    if (++_msg_for_yield >= 15) {
        _msg_for_yield = 0;
        coro->yeild();
    }

    return SRS_SUCCESS;
}