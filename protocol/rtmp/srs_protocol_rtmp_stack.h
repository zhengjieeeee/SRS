#pragma once

#include <memory>
#include <map>

#include "srs_kernel_flv.h"
#include "srs_kernel_buffer.h"
#include "srs_protocol_io.h"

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
    SrsProtocol(std::shared_ptr<ISrsProtocolReadWriter>& io);
    ~SrsProtocol() = default;

    srs_error_t recv_message(SrsRtmpCommonMessage** pkt);

private:
    srs_error_t recv_interlaced_message(SrsRtmpCommonMessage** pkt);
 
    srs_error_t read_basic_header(char& fmt, int& cid);

    srs_error_t read_message_header(SrsRtmpChunkStream* chunk, char fmt);

    srs_error_t read_message_payload(SrsRtmpChunkStream* chunk, SrsRtmpCommonMessage* msg);

private:
    std::shared_ptr<ISrsProtocolReadWriter> _io;
    SrsBuffer                               _recv_buffer;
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
