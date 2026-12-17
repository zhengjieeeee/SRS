#pragma once

#include <memory>

#include "http/srs_protocol_http_session.h"
#include "srs_protocol_io.h"

class SrsHttpFlvHandler : public ISrsHttpHandler
{
public:
    SrsHttpFlvHandler(std::shared_ptr<ISrsProtocolReadWriter> io);
    ~SrsHttpFlvHandler();

    srs_error_t on_request(const SrsHttpRequest* request) override;
};