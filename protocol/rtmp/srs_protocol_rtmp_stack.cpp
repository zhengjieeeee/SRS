#include <time.h>

#include "srs_core_util.h"
#include "srs_protocol_rtmp_stack.h"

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
        return srs_error_new(VALID_PTR, "", "SrsRtmpHandshakeBytes _c0c1 is not null");
    }

    _c0c1 = new char[SRS_RTMP_C0C1_SIZE];
    ssize_t n = 0;
    err = io->read_fully(_c0c1, SRS_RTMP_C0C1_SIZE, &n);
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FULLY_FAILED, "", "SrsRtmpHandshakeBytes read_c0c1 read fully failed");
    }

    if (n != SRS_RTMP_C0C1_SIZE) {
        return srs_error_new(READ_FULLY_FAILED, "", "SrsRtmpHandshakeBytes read_c0c1 read fully is not fully, n:%d", n);
    }

    if (_c0c1[0] != 0x03) {
        return srs_error_new(RTMP_VERSION_ERROR, "", "SrsRtmpHandshakeBytes read_c0c1 version error, version:%hhu", _c0c1[0]);
    }

    return err;
}

srs_error_t SrsRtmpHandshakeBytes::read_c2(ISrsProtocolReadWriter* io)
{
    srs_error_t err = SRS_SUCCESS;

    if (_c2) {
        return srs_error_new(VALID_PTR, "", "SrsRtmpHandshakeBytes _c2 is not null");
    }

    _c2 = new char[SRS_RTMP_C2_SIZE];
    ssize_t n = 0;
    if ((err = io->read_fully(_c2, SRS_RTMP_C2_SIZE, &n)) != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FULLY_FAILED, "", "SrsRtmpHandshakeBytes read_c2 failed");
    }


    return err;
}

srs_error_t SrsRtmpHandshakeBytes::create_s0s1s2(const char* c1)
{
    srs_error_t err = SRS_SUCCESS;

    if (_s0s1s2) {
        return srs_error_new(VALID_PTR, "", "SrsRtmpHandshakeBytes create_s0s1s2 _s0s1s2 is not null");
    }

    if (!_c0c1) {
        return srs_error_new(NULL_PTR, "", "SrsRtmpHandshakeBytes create_s0s1s2 _c0c1 is nullptr");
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

// SrsProtocol
SrsProtocol::SrsProtocol(std::shared_ptr<ISrsProtocolReadWriter>& io)
    : _io(io)
    , _recv_buffer(8 * 1024)
{
}

srs_error_t SrsProtocol::recv_message(SrsRtmpCommonMessage** pkt)
{
    srs_error_t err = SRS_SUCCESS;

    *pkt = nullptr;

    while (true) {
        SrsRtmpCommonMessage* msg = nullptr;
        if ((err = recv_interlaced_message(&msg)) != SRS_SUCCESS) {
            delete msg;
            return srs_error_wrap(err, READ_FAILED, "", "SrsProtocol recv message failed");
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

    // chunk stream basic header
    char fmt = 0;
    int cid = 0;
    if ((err = read_basic_header(fmt, cid)) != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FAILED, "", "SrsProtocol recv interlaced message read basic header failed");
    }

    SrsRtmpChunkStream* chunk = nullptr;

    if (cid < 16) {
        // most of the cid is 0-15, use the cache to speed up.
        chunk = _cs_cache[cid];
    } else {
        // use the map to find the chunk stream.
        if (_chunk_streams.find(cid) == _chunk_streams.end()) {
            chunk = new SrsRtmpChunkStream();
            _chunk_streams[cid] = chunk;
        } else {
            chunk = _chunk_streams[cid];
        }
    }

    // chunk stream message header
    if ((err = read_message_header(chunk, fmt)) != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FAILED, "", "SrsProtocol recv interlaced message read message header failed");
    }

    // chunk stream message payload
    SrsRtmpCommonMessage* msg = nullptr;
    if ((err = read_message_payload(chunk, msg)) != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FAILED, "", "SrsProtocol recv interlaced message read message payload failed");
    }

    // not get the entire RTMP packet, continue to read the next chunk.
    if (!msg)
        return err;

    *pkt = msg;

    return err;
}

/*
* bit7  bit6 | bit5 bit4 bit3 bit2 bit1 bit0
*  fmt(2b)        cid_low(6b)
*/ 
srs_error_t SrsProtocol::read_basic_header(char& fmt, int& cid)
{
    srs_error_t err = SRS_SUCCESS;

    ssize_t nread = 0;
    if ((err = _io->read(_recv_buffer.begin_write(), 1, &nread)) != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FAILED, "", "SrsProtocol read basic header read failed");
    }

    if (nread != 1) {
        return srs_error_new(READ_FAILED, "", "SrsProtocol read basic header read failed, nread:%d", nread);
    }

    _recv_buffer.written_bytes(nread);
    nread = 0;

    if (!_recv_buffer.read_1byte(fmt)) {
        return srs_error_new(READ_FAILED, "", "SrsProtocol read basic header read failed");
    }

    // 0x3F = 00111111 
    cid = fmt & 0x3F;
    // 0x03 = 00000011
    fmt = (fmt >> 6) & 0x03;


    if (cid > 1) {
        // cid is 2-63, no more bytes to read.
        return err;
    } else if (cid == 0) {
        // cid is 0, read 1 more byte to get the real cid, cid = 64 + 1 byte
        if ((err = _io->read(_recv_buffer.begin_write(), 1, &nread)) != SRS_SUCCESS) {
            return srs_error_wrap(err, READ_FAILED, "", "SrsProtocol read basic header read cid failed");
        }
        if (nread != 1) {
            return srs_error_new(READ_FAILED, "", "SrsProtocol read basic header read cid failed, nread:%d", nread);
        }

        char cid_low = 0;
        if (!_recv_buffer.read_1byte(cid_low)) {
            return srs_error_new(READ_FAILED, "", "SrsProtocol read basic header read cid failed");
        }

        cid = 64 + (uint8_t)cid_low;
    } else if (cid == 1) {
        // cid is 1, read 2 more bytes to get the real cid, cid = 64 + 2 bytes
        if ((err = _io->read(_recv_buffer.begin_write(), 2, &nread)) != SRS_SUCCESS) {
            return srs_error_wrap(err, READ_FAILED, "", "SrsProtocol read basic header read cid failed");
        }
        if (nread != 2) {
            return srs_error_new(READ_FAILED, "", "SrsProtocol read basic header read cid failed, nread:%d", nread);
        }

        char cid_low = 0;
        if (!_recv_buffer.read_1byte(cid_low)) {
            return srs_error_new(READ_FAILED, "", "SrsProtocol read basic header read cid failed");
        }
        char cid_high = 0;
        if (!_recv_buffer.read_1byte(cid_high)) {
            return srs_error_new(READ_FAILED, "", "SrsProtocol read basic header read cid failed");
        }
        cid = 64 + (uint8_t)cid_low + ((uint8_t)cid_high << 8);
    } else {
        return srs_error_new(STATE_ERROR, "", "SrsProtocol read basic header cid invalid, cid:%d", cid);
    }

    return err;
}

srs_error_t SrsProtocol::read_message_header(SrsRtmpChunkStream* chunk, char fmt)
{
    srs_error_t err = SRS_SUCCESS;

    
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
        return srs_error_wrap(err, RTMP_HANDSHAKE_ERROR, "", "SrsRtmpServer simple_hand_shake read_c0c1 failed");
    }

    err = _hand_shake->create_s0s1s2(_hand_shake->_c0c1 + 1);
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, RTMP_HANDSHAKE_ERROR, "", "SrsRtmpServer simple_hand_shake create_s0s1s2 failed");
    }

    ssize_t nwrite = 0;
    err = _io->write(_hand_shake->_s0s1s2, SRS_RTMP_S0S1S2_SIZE, &nwrite);
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, RTMP_HANDSHAKE_ERROR, "", "SrsRtmpServer simple_hand_shake write s0s1s2 failed");
    }

    err = _hand_shake->read_c2(_io.get());
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, RTMP_HANDSHAKE_ERROR, "", "SrsRtmpServer simple_hand_shake read_c2 failed");
    }

    _hand_shake.reset();

    return err;
}

srs_error_t SrsRtmpServer::recv_message(SrsRtmpCommonMessage** pkt)
{
    return _protocol->recv_message(pkt);
}