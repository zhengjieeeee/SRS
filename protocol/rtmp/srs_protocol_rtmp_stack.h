#pragma once

#include <memory>
#include <map>

#include "srs_kernel_buffer.h"
#include "srs_protocol_io.h"

struct SrsRtmpHandshakeBytes
{
    srs_error_t read_c0c1(std::shared_ptr<ISrsProtocolReadWriter> io);
    srs_error_t read_s0s1s2(std::shared_ptr<ISrsProtocolReadWriter> io);
    srs_error_t read_c2(std::shared_ptr<ISrsProtocolReadWriter> io);

    srs_error_t create_c0c1();
    srs_error_t create_s0s1s2(const char* c1);
    srs_error_t create_c2();

    void dispose();

    uint32_t _proxy_real_ip = 0;
    char* _c0c1 = nullptr;
    char* _s0s1s2 = nullptr;
    char* _c2 = nullptr;
};

class SrsRtmpChunkStream
{


};

class SrsProtocol
{

private:
    std::shared_ptr<ISrsProtocolReadWriter> _io;
    SrsBuffer                               _recv_buffer;
    std::map<int, SrsRtmpChunkStream*>      _chunk_streams;
};

class SrsRtmpServer
{
public:
    SrsRtmpServer(ISrsProtocolReadWriter* io);
    ~SrsRtmpServer();

    srs_error_t hand_shake();

private:
    std::shared_ptr<ISrsProtocolReadWriter> _io;
    std::unique_ptr<SrsRtmpHandshakeBytes> _hand_shake;
    std::unique_ptr<SrsProtocol> _protocol;
};

