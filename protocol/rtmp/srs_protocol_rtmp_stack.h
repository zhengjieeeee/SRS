#pragma once

#include <memory>
#include <map>

#include "srs_kernel_flv.h"
#include "srs_kernel_buffer.h"
#include "srs_protocol_io.h"
#include "srs_protocol_stream.h"

#define RTMP_FMT_TYPE0 0
#define RTMP_FMT_TYPE1 1
#define RTMP_FMT_TYPE2 2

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
public:
    SrsRtmpChunkStream(int cid);
    ~SrsRtmpChunkStream();

public:
    char                    _fmt;
    int                     _cid;
    SrsMessageHeader        _header;
    bool                    _has_extended_timestamp;
    SrsRtmpCommonMessage*   _msg;
    char*                   _writing_pos;
    int64_t                 _msg_count;
    int32_t                 _extended_timestamp;
};

class SrsProtocol
{
public:
    SrsProtocol(std::shared_ptr<ISrsProtocolReadWriter>& io);
    ~SrsProtocol();

    srs_error_t recv_message(SrsRtmpCommonMessage** pkt);

private:
    srs_error_t recv_interlaced_message(SrsRtmpCommonMessage** pkt);

    srs_error_t read_basic_header(char& fmt, int& cid);

    srs_error_t read_message_header(SrsRtmpChunkStream* chunk, char fmt);

    srs_error_t read_message_payload(SrsRtmpChunkStream* chunk, SrsRtmpCommonMessage** msg);

private:
    std::shared_ptr<ISrsProtocolReadWriter> _io;
    SrsStream                               _in_buffer;
    int                                     _in_chunk_size;
    std::vector<SrsRtmpChunkStream*>        _cs_cache;
    std::map<int, SrsRtmpChunkStream*>      _chunk_streams;
};

class SrsRtmpServer
{
public:
    SrsRtmpServer(std::shared_ptr<ISrsProtocolReadWriter>& io);
    ~SrsRtmpServer();

    srs_error_t simple_hand_shake();

    srs_error_t recv_message(SrsRtmpCommonMessage** pkt);
    
private:
    std::shared_ptr<ISrsProtocolReadWriter> _io;
    std::unique_ptr<SrsRtmpHandshakeBytes> _hand_shake;
    std::unique_ptr<SrsProtocol> _protocol;
};
