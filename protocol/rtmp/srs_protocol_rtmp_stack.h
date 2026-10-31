#pragma once

#include <memory>
#include <map>

#include "srs_kernel_buffer.h"
#include "srs_protocol_io.h"

class SrsRtmpHandshakeBytes
{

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

private:
    std::shared_ptr<ISrsProtocolReadWriter> _io;
    std::unique_ptr<SrsRtmpHandshakeBytes> _hand_shake;
    std::unique_ptr<SrsProtocol> _protocol;
};

