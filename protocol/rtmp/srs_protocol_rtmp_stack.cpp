#include <time.h>
#include <string.h>

#include "srs_core_util.h"
#include "srs_protocol_rtmp_stack.h"
#include "srs_protocol_log.h"

// SrsRtmpHandshakeBytes
constexpr int SRS_RTMP_C0C1_SIZE   = 1537;
constexpr int SRS_RTMP_S0S1S2_SIZE = 3073;
constexpr int SRS_RTMP_C2_SIZE     = 1536;

SrsRtmpHandshakeBytes::SrsRtmpHandshakeBytes()
    : _proxy_real_ip(0)
    , _c0c1(nullptr)
    , _s0s1s2(nullptr)
    , _c2(nullptr)
{
}

SrsRtmpHandshakeBytes::~SrsRtmpHandshakeBytes()
{
    dispose();
}

srs_error_t SrsRtmpHandshakeBytes::read_c0c1(ISrsProtocolReadWriter* io)
{
    srs_error_t err = SRS_SUCCESS;

    if (_c0c1) {
        return srs_error_new(VALID_PTR, "SrsRtmpHandshakeBytes _c0c1 is not null");
    }

    _c0c1 = new char[SRS_RTMP_C0C1_SIZE];
    ssize_t n = 0;
    err = io->read_fully(_c0c1, SRS_RTMP_C0C1_SIZE, &n);
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FULLY_FAILED, "SrsRtmpHandshakeBytes read_c0c1 read fully failed");
    }

    if (n != SRS_RTMP_C0C1_SIZE) {
        return srs_error_new(READ_FULLY_FAILED, "SrsRtmpHandshakeBytes read_c0c1 read fully is not fully, n:%d", n);
    }

    if (_c0c1[0] != 0x03) {
        return srs_error_new(RTMP_VERSION_ERROR, "SrsRtmpHandshakeBytes read_c0c1 version error, version:%hhu", _c0c1[0]);
    }

    return err;
}

srs_error_t SrsRtmpHandshakeBytes::read_c2(ISrsProtocolReadWriter* io)
{
    srs_error_t err = SRS_SUCCESS;

    if (_c2) {
        return srs_error_new(VALID_PTR, "SrsRtmpHandshakeBytes _c2 is not null");
    }

    _c2 = new char[SRS_RTMP_C2_SIZE];
    ssize_t n = 0;
    if ((err = io->read_fully(_c2, SRS_RTMP_C2_SIZE, &n)) != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FULLY_FAILED, "SrsRtmpHandshakeBytes read_c2 failed");
    }


    return err;
}

srs_error_t SrsRtmpHandshakeBytes::create_s0s1s2(const char* c1)
{
    srs_error_t err = SRS_SUCCESS;

    if (_s0s1s2) {
        return srs_error_new(VALID_PTR, "SrsRtmpHandshakeBytes create_s0s1s2 _s0s1s2 is not null");
    }

    if (!_c0c1) {
        return srs_error_new(NULL_PTR, "SrsRtmpHandshakeBytes create_s0s1s2 _c0c1 is nullptr");
    }

    _s0s1s2 = new char[SRS_RTMP_S0S1S2_SIZE];
    generate_random_bytes(_s0s1s2, SRS_RTMP_S0S1S2_SIZE);

    SrsBuffer stream(_s0s1s2, 9);
    stream.write_1bytes(0x03);
    stream.write_4bytes(((int32_t) ::time(NULL)));
    stream.append(_c0c1 + 1, 4);

    memcpy(_s0s1s2 + SRS_RTMP_C0C1_SIZE, c1, SRS_RTMP_C0C1_SIZE - 1);

    return err;
}

void SrsRtmpHandshakeBytes::dispose()
{
    delete[] _c0c1;   _c0c1   = nullptr;
    delete[] _s0s1s2; _s0s1s2 = nullptr;
    delete[] _c2;     _c2     = nullptr;
}

// SrsRtmpChunkStream
SrsRtmpChunkStream::SrsRtmpChunkStream(int cid)
    : _fmt(0)
    , _cid(cid)
    , _has_extended_timestamp(false)
    , _msg(nullptr)
    , _writing_pos(nullptr)
    , _msg_count(0)
    , _extended_timestamp(0)
{
    _header._prefer_cid = cid;
}

SrsRtmpChunkStream::~SrsRtmpChunkStream()
{
    if (_msg) {
        delete _msg;
        _msg = nullptr;
    }
}

// SrsProtocol
SrsProtocol::SrsProtocol(std::shared_ptr<ISrsProtocolReadWriter>& io)
    : _io(io)
    , _in_buffer(8 * 1024)
    , _in_chunk_size(128)
{
    _cs_cache.resize(16, nullptr);
}

SrsProtocol::~SrsProtocol()
{
    for (size_t i = 0; i < _cs_cache.size(); i++) {
        delete _cs_cache[i];
    }

    for (std::map<int, SrsRtmpChunkStream*>::iterator it = _chunk_streams.begin();
        it != _chunk_streams.end(); ++it) {
        delete it->second;
    }
}

srs_error_t SrsProtocol::recv_message(SrsRtmpCommonMessage** pkt)
{
    srs_error_t err = SRS_SUCCESS;

    *pkt = nullptr;

    while (true) {
        SrsRtmpCommonMessage* msg = nullptr;
        if ((err = recv_interlaced_message(&msg)) != SRS_SUCCESS) {
            delete msg;
            return srs_error_wrap(err, READ_FAILED, "SrsProtocol recv message failed");
        }

        if (!msg)
            continue;

        if (msg->size() <= 0) {
            delete msg;
            continue;
        }

        *pkt = msg;
        break;
    }

    return err;
}

srs_error_t SrsProtocol::recv_interlaced_message(SrsRtmpCommonMessage** pkt)
{
    srs_error_t err = SRS_SUCCESS;

    char fmt = 0;
    int cid = 0;
    if ((err = read_basic_header(fmt, cid)) != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FAILED, "SrsProtocol recv interlaced message read basic header failed");
    }

    SrsRtmpChunkStream* chunk = nullptr;

    if (cid < 16) {
        chunk = _cs_cache[cid];
        if (!chunk) {
            chunk = _cs_cache[cid] = new SrsRtmpChunkStream(cid);
        }
    } else {
        if (_chunk_streams.find(cid) == _chunk_streams.end()) {
            chunk = _chunk_streams[cid] = new SrsRtmpChunkStream(cid);
        } else {
            chunk = _chunk_streams[cid];
        }
    }

    if ((err = read_message_header(chunk, fmt)) != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FAILED, "SrsProtocol recv interlaced message read message header failed");
    }

    SrsRtmpCommonMessage* msg = nullptr;
    if ((err = read_message_payload(chunk, &msg)) != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FAILED, "SrsProtocol recv interlaced message read message payload failed");
    }

    if (!msg)
        return err;

    *pkt = msg;

    return err;
}

srs_error_t SrsProtocol::read_basic_header(char& fmt, int& cid)
{
    srs_error_t err = SRS_SUCCESS;

    if ((err = _in_buffer.recv(_io.get(), 1)) != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FAILED, "SrsProtocol read basic header recv failed");
    }

    char fmt_cid = 0;
    if (!_in_buffer.read_1byte(fmt_cid)) {
        return srs_error_new(READ_FAILED, "SrsProtocol read basic header read failed");
    }

    cid = fmt_cid & 0x3F;
    fmt = (fmt_cid >> 6) & 0x03;

    if (cid > 1) {
        return err;
    }

    if (cid == 0) {
        if ((err = _in_buffer.recv(_io.get(), 1)) != SRS_SUCCESS) {
            return srs_error_wrap(err, READ_FAILED, "SrsProtocol read basic header recv cid failed");
        }

        char cid_low = 0;
        if (!_in_buffer.read_1byte(cid_low)) {
            return srs_error_new(READ_FAILED, "SrsProtocol read basic header read cid failed");
        }

        cid = 64 + (uint8_t)cid_low;
    } else {
        if ((err = _in_buffer.recv(_io.get(), 2)) != SRS_SUCCESS) {
            return srs_error_wrap(err, READ_FAILED, "SrsProtocol read basic header recv cid failed");
        }

        char cid_low = 0;
        char cid_high = 0;
        if (!_in_buffer.read_1byte(cid_low) || !_in_buffer.read_1byte(cid_high)) {
            return srs_error_new(READ_FAILED, "SrsProtocol read basic header read cid failed");
        }

        cid = 64 + (uint8_t)cid_low + ((uint8_t)cid_high << 8);
    }

    return err;
}

srs_error_t SrsProtocol::read_message_header(SrsRtmpChunkStream* chunk, char fmt)
{
    srs_error_t err = SRS_SUCCESS;

    bool is_first_chunk_of_msg = !chunk->_msg;

    if (chunk->_msg_count == 0 && fmt != RTMP_FMT_TYPE0) {
        if (fmt == RTMP_FMT_TYPE1) {
            LOG_WARN_PROTOCOL("SrsProtocol read message header, fresh chunk starts with fmt=1");
        } else {
            return srs_error_new(STATE_ERROR, "SrsProtocol read message header, fresh chunk expect fmt=0, actual:%d", fmt);
        }
    }

    if (chunk->_msg && fmt == RTMP_FMT_TYPE0) {
        return srs_error_new(STATE_ERROR, "SrsProtocol read message header, for exist chunk the fmt should not be 0");
    }

    if (!chunk->_msg) {
        chunk->_msg = new SrsRtmpCommonMessage();
        chunk->_writing_pos = chunk->_msg->payload();
    }

    static char mh_sizes[] = {11, 7, 3, 0};
    int mh_size = mh_sizes[(int)fmt];

    if (mh_size > 0 && (err = _in_buffer.recv(_io.get(), mh_size)) != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FAILED, "SrsProtocol read message header recv %d bytes failed", mh_size);
    }

    if (fmt <= RTMP_FMT_TYPE2) {
        int32_t timestamp_delta = 0;
        char* pp = (char*)&timestamp_delta;
        if (!_in_buffer.read_1byte(pp[2]) || !_in_buffer.read_1byte(pp[1]) || !_in_buffer.read_1byte(pp[0])) {
            return srs_error_new(READ_FAILED, "SrsProtocol read message header read timestamp delta failed");
        }
        chunk->_header._timestamp_delta = timestamp_delta;

        chunk->_has_extended_timestamp = (timestamp_delta >= RTMP_EXTENDED_TIMESTAMP);

        if (fmt <= RTMP_FMT_TYPE1) {
            int32_t payload_length = 0;
            pp = (char*)&payload_length;
            if (!_in_buffer.read_1byte(pp[2]) || !_in_buffer.read_1byte(pp[1]) || !_in_buffer.read_1byte(pp[0])) {
                return srs_error_new(READ_FAILED, "SrsProtocol read message header read payload length failed");
            }

            if (!is_first_chunk_of_msg && chunk->_header._payload_length != payload_length) {
                return srs_error_new(STATE_ERROR, "SrsProtocol read message header, msg in chunk size:%d cannot change to %d",
                    chunk->_header._payload_length, payload_length);
            }

            chunk->_header._payload_length = payload_length;

            char message_type = 0;
            if (!_in_buffer.read_1byte(message_type)) {
                return srs_error_new(READ_FAILED, "SrsProtocol read message header read message type failed");
            }
            chunk->_header._message_type = message_type;

            if (fmt == RTMP_FMT_TYPE0) {
                int32_t stream_id = 0;
                pp = (char*)&stream_id;
                if (!_in_buffer.read_1byte(pp[0]) || !_in_buffer.read_1byte(pp[1])
                    || !_in_buffer.read_1byte(pp[2]) || !_in_buffer.read_1byte(pp[3])) {
                    return srs_error_new(READ_FAILED, "SrsProtocol read message header read stream id failed");
                }
                chunk->_header._stream_id = stream_id;
            }
        }
    }

    if (chunk->_has_extended_timestamp) {
        if ((err = _in_buffer.recv(_io.get(), 4)) != SRS_SUCCESS) {
            return srs_error_wrap(err, READ_FAILED, "SrsProtocol read message header recv ext timestamp failed");
        }

        uint32_t timestamp = 0;
        char* pp = (char*)&timestamp;
        if (!_in_buffer.read_1byte(pp[3]) || !_in_buffer.read_1byte(pp[2])
            || !_in_buffer.read_1byte(pp[1]) || !_in_buffer.read_1byte(pp[0])) {
            return srs_error_new(READ_FAILED, "SrsProtocol read message header read ext timestamp failed");
        }
        timestamp &= 0x7fffffff;

        chunk->_extended_timestamp = (int32_t)timestamp;
    }

    uint32_t timestamp = chunk->_has_extended_timestamp
        ? (uint32_t)chunk->_extended_timestamp : (uint32_t)chunk->_header._timestamp_delta;

    if (fmt == RTMP_FMT_TYPE0) {
        chunk->_header._timestamp = timestamp;
    } else if (is_first_chunk_of_msg) {
        chunk->_header._timestamp += timestamp;
    }
    chunk->_header._timestamp &= 0x7fffffff;

    chunk->_msg->_header = chunk->_header;
    chunk->_msg_count++;

    return err;
}

srs_error_t SrsProtocol::read_message_payload(SrsRtmpChunkStream* chunk, SrsRtmpCommonMessage** pmsg)
{
    srs_error_t err = SRS_SUCCESS;

    *pmsg = nullptr;

    if (chunk->_header._payload_length <= 0) {
        *pmsg = chunk->_msg;
        chunk->_msg = nullptr;
        chunk->_writing_pos = nullptr;
        return err;
    }

    int nn_written = (int)(chunk->_writing_pos - chunk->_msg->payload());
    int payload_size = chunk->_header._payload_length - nn_written;
    payload_size = payload_size < _in_chunk_size ? payload_size : _in_chunk_size;

    if (!chunk->_msg->payload()) {
        chunk->_msg->create_payload(chunk->_header._payload_length);
        chunk->_writing_pos = chunk->_msg->payload();
    }

    if ((err = _in_buffer.recv(_io.get(), payload_size)) != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FAILED, "SrsProtocol read message payload recv %d bytes failed", payload_size);
    }

    char* slice = _in_buffer.read_slice(payload_size);
    if (!slice) {
        return srs_error_new(READ_FAILED, "SrsProtocol read message payload read slice failed");
    }
    memcpy(chunk->_writing_pos, slice, payload_size);
    chunk->_writing_pos += payload_size;

    nn_written = (int)(chunk->_writing_pos - chunk->_msg->payload());
    if (nn_written == chunk->_header._payload_length) {
        *pmsg = chunk->_msg;
        chunk->_msg = nullptr;
        chunk->_writing_pos = nullptr;
        return err;
    }

    return err;
}

// SrsRtmpServer
SrsRtmpServer::SrsRtmpServer(std::shared_ptr<ISrsProtocolReadWriter>& io)
    : _io(io)
    , _hand_shake(std::make_unique<SrsRtmpHandshakeBytes>())
    , _protocol(std::make_unique<SrsProtocol>(io))
{
}

SrsRtmpServer::~SrsRtmpServer()
{

}

srs_error_t SrsRtmpServer::simple_hand_shake()
{
    srs_error_t err = SRS_SUCCESS;

    err = _hand_shake->read_c0c1(_io.get());
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, RTMP_HANDSHAKE_ERROR, "SrsRtmpServer simple_hand_shake read_c0c1 failed");
    }

    err = _hand_shake->create_s0s1s2(_hand_shake->_c0c1 + 1);
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, RTMP_HANDSHAKE_ERROR, "SrsRtmpServer simple_hand_shake create_s0s1s2 failed");
    }

    ssize_t nwrite = 0;
    err = _io->write(_hand_shake->_s0s1s2, SRS_RTMP_S0S1S2_SIZE, &nwrite);
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, RTMP_HANDSHAKE_ERROR, "SrsRtmpServer simple_hand_shake write s0s1s2 failed");
    }

    err = _hand_shake->read_c2(_io.get());
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, RTMP_HANDSHAKE_ERROR, "SrsRtmpServer simple_hand_shake read_c2 failed");
    }

    _hand_shake.reset();

    return err;
}

srs_error_t SrsRtmpServer::recv_message(SrsRtmpCommonMessage** pkt)
{
    return _protocol->recv_message(pkt);
}
