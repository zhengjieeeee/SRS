#pragma once

#include <memory>
#include <vector>

#include "srs_kernel_packet.h"
#include "srs_kernel_flv.h"
#include "srs_protocol_io.h"

class SrsHttpFlvServer
{
public:
    SrsHttpFlvServer(std::shared_ptr<ISrsProtocolWriter> io);

    srs_error_t send_header();

    srs_error_t send_and_free_messages(std::vector<SrsMediaPacket*>& msgs);

private:
    std::shared_ptr<ISrsProtocolWriter> _io;
    std::unique_ptr<SrsFlvTransmuxer>   _encoder;
    bool                                _header_sent;
    bool                                _flv_header_sent;
};