#include <time.h>
#include <string.h>

#include "srs_core_util.h"
#include "srs_protocol_rtmp_stack.h"
#include "srs_protocol_log.h"

// SrsRtmpHandshakeBytes
constexpr int SRS_RTMP_C0C1_SIZE   = 1537;
constexpr int SRS_RTMP_S0S1S2_SIZE = 3073;
constexpr int SRS_RTMP_C2_SIZE     = 1536;

// 
srs_error_t SrsRtmpCommand::to_msg(SrsRtmpCommonMessage* msg, int stream_id)
{
    srs_error_t err = SRS_SUCCESS;

    int size = 0;
    char* payload = nullptr;
    if ((err = encode(size, payload)) != SRS_SUCCESS) {
        return srs_error_wrap(err, RTMP_ENCODE_ERROR, "encode command failed");
    }

    if (size <= 0 || payload == nullptr) {
        LOG_WARN_PROTOCOL("packet is empty, ignore empty message, size=%d, payload=%p", size, payload);
        return err;
    }

    SrsMessageHeader header;
    header._payload_length = size;
    header._message_type = get_message_type();
    header._stream_id = stream_id;
    header._prefer_cid = get_prefer_cid();

    if ((err = msg->create(&header, payload, size)) != SRS_SUCCESS) {
        return srs_error_wrap(err, RTMP_ENCODE_ERROR, "create message failed");
    }

    return err;
}

srs_error_t SrsRtmpCommand::encode(int& size, char*& payload)
{

}

srs_error_t SrsRtmpCommand::decode(SrsBuffer* stream)
{

}

int SrsRtmpCommand::get_prefer_cid()
{

}

int SrsRtmpCommand::get_message_type()
{

}

int SrsRtmpCommand::get_size()
{

}

srs_error_t SrsRtmpCommand::encode_packet(SrsBuffer* stream)
{

}

// SrsRtmpHandshakeBytes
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
        return srs_error_new(VALID_PTR, "_c0c1 is not null");
    }

    _c0c1 = new char[SRS_RTMP_C0C1_SIZE];
    ssize_t n = 0;
    err = io->read_fully(_c0c1, SRS_RTMP_C0C1_SIZE, &n);
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FULLY_FAILED, "read C0/C1 fully failed");
    }

    if (n != SRS_RTMP_C0C1_SIZE) {
        return srs_error_new(READ_FULLY_FAILED, "incomplete C0/C1 read, actual:%d", n);
    }

    if (_c0c1[0] != 0x03) {
        return srs_error_new(RTMP_VERSION_ERROR, "unsupported RTMP version:%hhu", _c0c1[0]);
    }

    return err;
}

srs_error_t SrsRtmpHandshakeBytes::read_c2(ISrsProtocolReadWriter* io)
{
    srs_error_t err = SRS_SUCCESS;

    if (_c2) {
        return srs_error_new(VALID_PTR, "_c2 is not null");
    }

    _c2 = new char[SRS_RTMP_C2_SIZE];
    ssize_t n = 0;
    if ((err = io->read_fully(_c2, SRS_RTMP_C2_SIZE, &n)) != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FULLY_FAILED, "read C2 failed");
    }


    return err;
}

srs_error_t SrsRtmpHandshakeBytes::create_s0s1s2(const char* c1)
{
    srs_error_t err = SRS_SUCCESS;

    if (_s0s1s2) {
        return srs_error_new(VALID_PTR, "_s0s1s2 is not null");
    }

    if (!_c0c1) {
        return srs_error_new(NULL_PTR, "_c0c1 is nullptr");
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

// SrsRtmpProtocol
SrsRtmpProtocol::SrsRtmpProtocol(std::shared_ptr<ISrsProtocolReadWriter>& io)
    : _io(io)
    , _in_buffer(8 * 1024)
    , _in_chunk_size(128)
{
    _cs_cache.resize(16, nullptr);
}

SrsRtmpProtocol::~SrsRtmpProtocol()
{
    for (size_t i = 0; i < _cs_cache.size(); i++) {
        delete _cs_cache[i];
    }

    for (std::map<int, SrsRtmpChunkStream*>::iterator it = _chunk_streams.begin();
        it != _chunk_streams.end(); ++it) {
        delete it->second;
    }
}

srs_error_t SrsRtmpProtocol::recv_message(SrsRtmpCommonMessage** pkt)
{
    srs_error_t err = SRS_SUCCESS;

    *pkt = nullptr;

    while (true) {
        SrsRtmpCommonMessage* msg = nullptr;
        if ((err = recv_interlaced_message(&msg)) != SRS_SUCCESS) {
            delete msg;
            return srs_error_wrap(err, READ_FAILED, "receive message failed");
        }

        if (!msg)
            continue;

        if (msg->size() <= 0 || msg->_header._payload_length <= 0) {
            LOG_TRACE_PROTOCOL("ignore empty message, type=%d, size=%d, payload_length=%d",
                msg->_header._message_type, msg->size(), msg->_header._payload_length);
            delete msg;
            continue;
        }

        if ((err = on_recv_message(msg)) != SRS_SUCCESS) {
            delete msg;
            return srs_error_wrap(err, READ_FAILED, "on receive message failed");
        }

        *pkt = msg;
        break;
    }

    return err;
}

srs_error_t SrsRtmpProtocol::recv_interlaced_message(SrsRtmpCommonMessage** pkt)
{
    srs_error_t err = SRS_SUCCESS;

    char fmt = 0;
    int cid = 0;
    if ((err = read_basic_header(fmt, cid)) != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FAILED, "read basic header failed");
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
        return srs_error_wrap(err, READ_FAILED, "read message header failed");
    }

    SrsRtmpCommonMessage* msg = nullptr;
    if ((err = read_message_payload(chunk, &msg)) != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FAILED, "read message payload failed");
    }

    if (!msg)
        return err;

    *pkt = msg;

    return err;
}

/*
* bit7  bit6 | bit5 bit4 bit3 bit2 bit1 bit0
*  fmt(2b)        cid_low(6b)
*/
srs_error_t SrsRtmpProtocol::read_basic_header(char& fmt, int& cid)
{
    srs_error_t err = SRS_SUCCESS;

    if ((err = _in_buffer.recv_fully(_io.get(), 1)) != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FAILED, "recv failed");
    }

    char fmt_cid = 0;
    if (!_in_buffer.read_1byte(fmt_cid)) {
        return srs_error_new(READ_FAILED, "read failed");
    }

    // 0x3F = 00111111
    cid = fmt_cid & 0x3F;
    // 0x03 = 00000011
    fmt = (fmt_cid >> 6) & 0x03;

    if (cid > 1) {
        // cid is 2-63, no more bytes to read.
        return err;
    }

    if (cid == 0) {
        // cid is 0, read 1 more byte to get the real cid, cid = 64 + 1 byte
        if ((err = _in_buffer.recv_fully(_io.get(), 1)) != SRS_SUCCESS) {
            return srs_error_wrap(err, READ_FAILED, "recv cid failed");
        }

        char cid_low = 0;
        if (!_in_buffer.read_1byte(cid_low)) {
            return srs_error_new(READ_FAILED, "read cid failed");
        }

        cid = 64 + (uint8_t)cid_low;
    } else {
        // cid is 1, read 2 more bytes to get the real cid, cid = 64 + 2 bytes
        if ((err = _in_buffer.recv_fully(_io.get(), 2)) != SRS_SUCCESS) {
            return srs_error_wrap(err, READ_FAILED, "recv cid failed");
        }

        char cid_low = 0;
        char cid_high = 0;
        if (!_in_buffer.read_1byte(cid_low) || !_in_buffer.read_1byte(cid_high)) {
            return srs_error_new(READ_FAILED, "read cid failed");
        }

        cid = 64 + (uint8_t)cid_low + ((uint8_t)cid_high << 8);
    }

    return err;
}

srs_error_t SrsRtmpProtocol::read_message_header(SrsRtmpChunkStream* chunk, char fmt)
{
    srs_error_t err = SRS_SUCCESS;

    bool is_first_chunk_of_msg = !chunk->_msg;

    // if msg count = 0 ,the cid channel is empty, fmt must be RTMP_FMT_TYPE0
    if (chunk->_msg_count == 0 && fmt != RTMP_FMT_TYPE0) {
        // Ping message compatible with librtmp
        if (fmt == RTMP_FMT_TYPE1) {
            LOG_WARN_PROTOCOL("fresh chunk starts with fmt=1");
        } else {
            return srs_error_new(STATE_ERROR, "fresh chunk expects fmt=0, actual:%d", fmt);
        }
    }

    // msg != nullptr, the last message is still recing, but fmt = RTMP_FMT_TYPE0 means a new message
    if (chunk->_msg && fmt == RTMP_FMT_TYPE0) {
        return srs_error_new(STATE_ERROR, "existing chunk must not start with fmt=0");
    }

    if (!chunk->_msg) {
        chunk->_msg = new SrsRtmpCommonMessage();
        chunk->_writing_pos = chunk->_msg->payload();
    }

    // read message header according to fmt
    /*
    * fmt0 -> 11 bytes (full header)
    * fmt1 -> 7 bytes  (miss stream id)
    * fmt2 -> 3 bytes  (only timestamp delta)
    * fmt3 -> 0 byte   (reuse the cache header without reading any byte)
    */
    static char mh_sizes[] = {11, 7, 3, 0};
    int mh_size = mh_sizes[(int)fmt];

    if (mh_size > 0 && (err = _in_buffer.recv_fully(_io.get(), mh_size)) != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FAILED, "recv %d bytes failed", mh_size);
    }

    if (fmt <= RTMP_FMT_TYPE2) {
        // read 3 bytes timestamp delta, 24-bits big-endian
        int32_t timestamp_delta = 0;
        char* pp = (char*)&timestamp_delta;
        if (!_in_buffer.read_1byte(pp[2]) || !_in_buffer.read_1byte(pp[1]) || !_in_buffer.read_1byte(pp[0])) {
            return srs_error_new(READ_FAILED, "read timestamp delta failed");
        }
        chunk->_header._timestamp_delta = timestamp_delta;

        chunk->_has_extended_timestamp = (timestamp_delta >= RTMP_EXTENDED_TIMESTAMP);

        if (fmt <= RTMP_FMT_TYPE1) {
            // read 3 bytes payload length, 24-bits big-endian
            int32_t payload_length = 0;
            pp = (char*)&payload_length;
            if (!_in_buffer.read_1byte(pp[2]) || !_in_buffer.read_1byte(pp[1]) || !_in_buffer.read_1byte(pp[0])) {
                return srs_error_new(READ_FAILED, "read payload length failed");
            }

            // For subsequent fragments of the same message, the payload_length can't change!
            if (!is_first_chunk_of_msg && chunk->_header._payload_length != payload_length) {
                return srs_error_new(STATE_ERROR, "message payload length cannot change from %d to %d",
                    chunk->_header._payload_length, payload_length);
            }

            chunk->_header._payload_length = payload_length;

            char message_type = 0;
            if (!_in_buffer.read_1byte(message_type)) {
                return srs_error_new(READ_FAILED, "read message type failed");
            }
            // read 1 byte message type, (srs_kernel_flv.h Audio 8 / Video 9 / Command 18)
            chunk->_header._message_type = message_type;

            if (fmt == RTMP_FMT_TYPE0) {
                // read 4 bytes stream id, 32-bits little-endian
                int32_t stream_id = 0;
                pp = (char*)&stream_id;
                if (!_in_buffer.read_1byte(pp[0]) || !_in_buffer.read_1byte(pp[1])
                    || !_in_buffer.read_1byte(pp[2]) || !_in_buffer.read_1byte(pp[3])) {
                    return srs_error_new(READ_FAILED, "read stream id failed");
                }
                chunk->_header._stream_id = stream_id;
            }
        }
    }

    if (chunk->_has_extended_timestamp) {
        if ((err = _in_buffer.recv_fully(_io.get(), 4)) != SRS_SUCCESS) {
            return srs_error_wrap(err, READ_FAILED, "recv ext timestamp failed");
        }

        uint32_t timestamp = 0;
        char* pp = (char*)&timestamp;
        if (!_in_buffer.read_1byte(pp[3]) || !_in_buffer.read_1byte(pp[2])
            || !_in_buffer.read_1byte(pp[1]) || !_in_buffer.read_1byte(pp[0])) {
            return srs_error_new(READ_FAILED, "read ext timestamp failed");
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

srs_error_t SrsRtmpProtocol::read_message_payload(SrsRtmpChunkStream* chunk, SrsRtmpCommonMessage** pmsg)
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

    if ((err = _in_buffer.recv_fully(_io.get(), payload_size)) != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FAILED, "recv %d bytes failed", payload_size);
    }

    char* slice = _in_buffer.read_slice(payload_size);
    if (!slice) {
        return srs_error_new(READ_FAILED, "read slice failed");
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

srs_error_t SrsRtmpProtocol::on_recv_message(SrsRtmpCommonMessage* pkt)
{
    srs_error_t err = SRS_SUCCESS;


    return err;
}

// todo
srs_error_t SrsRtmpProtocol::response_acknowledgement_message()
{
    srs_error_t err = SRS_SUCCESS;

    if (_in_ack_size._window <= 0) {
        return err;
    }

    uint32_t delta = (uint32_t)(_io->get_recv_bytes() - _in_ack_size._recv_bytes);
    if (delta < _in_ack_size._window / 2) {
        return err;
    }
    _in_ack_size._recv_bytes = _io->get_recv_bytes();

    uint32_t sequence_number = _in_ack_size._sequence_number + delta;
    if (sequence_number > 0xf0000000) {
        sequence_number = delta;
    }
    _in_ack_size._sequence_number = sequence_number;


    return err;
}

// SrsRtmpServer
SrsRtmpServer::SrsRtmpServer(std::shared_ptr<ISrsProtocolReadWriter>& io)
    : _io(io)
    , _hand_shake(std::make_unique<SrsRtmpHandshakeBytes>())
    , _protocol(std::make_unique<SrsRtmpProtocol>(io))
{
}

srs_error_t SrsRtmpServer::simple_hand_shake()
{
    srs_error_t err = SRS_SUCCESS;

    err = _hand_shake->read_c0c1(_io.get());
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, RTMP_HANDSHAKE_ERROR, "read C0/C1 failed");
    }

    err = _hand_shake->create_s0s1s2(_hand_shake->_c0c1 + 1);
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, RTMP_HANDSHAKE_ERROR, "create S0/S1/S2 failed");
    }

    ssize_t nwrite = 0;
    err = _io->write_fully(_hand_shake->_s0s1s2, SRS_RTMP_S0S1S2_SIZE, &nwrite);
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, RTMP_HANDSHAKE_ERROR, "write S0/S1/S2 failed");
    }

    err = _hand_shake->read_c2(_io.get());
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, RTMP_HANDSHAKE_ERROR, "read C2 failed");
    }

    _hand_shake.reset();

    return err;
}

srs_error_t SrsRtmpServer::identify_client(SrsRtmpConnType& type, std::string& stream_key, int& stream_id)
{
    srs_error_t err = SRS_SUCCESS;

    return err;
}

srs_error_t SrsRtmpServer::recv_message(SrsRtmpCommonMessage** pkt)
{
    return _protocol->recv_message(pkt);
}

srs_error_t SrsRtmpServer::send_and_free_messages(const std::vector<SrsMediaPacket*>& msgs, int stream_id)
{
    srs_error_t err = SRS_SUCCESS;

    for (auto msg : msgs) {
        if (!msg) continue;
        msg->_stream_id = stream_id;
    }

    if ((err = do_send_and_free_messages(msgs)) != SRS_SUCCESS) {
        return srs_error_wrap(err, RTMP_ENCODE_ERROR, "send and free messages failed");
    }

    return err;
}

// todo
srs_error_t SrsRtmpServer::do_send_and_free_messages(const std::vector<SrsMediaPacket*>& msgs)
{
    srs_error_t err = SRS_SUCCESS;


    return err;
}