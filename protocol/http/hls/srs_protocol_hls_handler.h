#pragma once

#include "http/srs_protocol_http_session.h"

class SrsHlsHandler : public ISrsHttpHandler
{
public:
    SrsHlsHandler(std::shared_ptr<ISrsProtocolReadWriter> io);

    srs_error_t on_request(const SrsHttpRequest* request) override;
};