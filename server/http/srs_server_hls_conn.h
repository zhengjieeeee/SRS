#pragma once

#include <memory>
#include <string>

#include "srs_protocol_socket.h"
#include "http/srs_protocol_http_session.h"
#include "srs_server_conn.h"

class SrsHlsConn : public ISrsConn
{
public:
    SrsHlsConn(std::shared_ptr<ISrsProtocolReadWriter> io);
    ~SrsHlsConn() override;

    srs_error_t start() override;

    void stop(const std::string& reason) override;

    const std::string& get_id() override;

    const std::string& desc() override;

private:
    void loop() override;
    srs_error_t on_request(const SrsHttpRequest* request);

private:
    std::shared_ptr<ISrsProtocolReadWriter> _io;
    std::string                             _id;
    std::unique_ptr<SrsCoroutine>           _coro;
    std::unique_ptr<SrsHttpParser>          _parser;
};
