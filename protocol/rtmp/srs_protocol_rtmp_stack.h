#pragma once

#include <memory>
#include <map>

#include "srs_kernel_buffer.h"
#include "srs_protocol_io.h"

enum SrsMediaType
{
    SRS_MEDIA_TYPE_AUDIO    = 8,
    SRS_MEDIA_TYPE_VIDEO    = 9,
    SRS_MEDIA_TYPE_METADATA = 18,
};

struct SrsMediaPacket
{
public:
    SrsMediaPacket();
    ~SrsMediaPacket();

    SrsMediaPacket(const SrsMediaPacket&) = delete;
    SrsMediaPacket& operator=(const SrsMediaPacket&) = delete;

    SrsMediaPacket* copy();

    bool is_audio() const;
    bool is_video() const;
    bool is_av() const;
    bool is_sequence_header() const;

    SrsMediaType    _type;       // SrsMediaType
    uint32_t        _timestamp;  // ms
    char*           _payload;
    int             _size;
};

struct SrsRtmpHandshakeBytes
{
    SrsRtmpHandshakeBytes();
    ~SrsRtmpHandshakeBytes();

    srs_error_t read_c0c1(ISrsProtocolReadWriter* io);
    srs_error_t read_c2(ISrsProtocolReadWriter* io);
    srs_error_t create_s0s1s2(const char* c1);

    void dispose();

    uint32_t _proxy_real_ip;
    char* _c0c1;
    char* _s0s1s2;
    char* _c2;
};

class SrsRtmpChunkStream
{


};

class SrsProtocol
{
public:
    SrsProtocol(std::shared_ptr<ISrsProtocolReadWriter> io);
    ~SrsProtocol() = default;

private:
    std::shared_ptr<ISrsProtocolReadWriter>                 _io;
    SrsBuffer                                               _recv_buffer;
    std::map<int, std::shared_ptr<SrsRtmpChunkStream>>      _chunk_streams;
};

class SrsRtmpServer
{
public:
    SrsRtmpServer(std::shared_ptr<ISrsProtocolReadWriter> io);
    ~SrsRtmpServer();

    srs_error_t simple_hand_shake();

    srs_error_t recv_message(SrsMediaPacket* pkt);
    
private:
    std::shared_ptr<ISrsProtocolReadWriter> _io;
    std::unique_ptr<SrsRtmpHandshakeBytes> _hand_shake;
    std::unique_ptr<SrsProtocol> _protocol;
};
