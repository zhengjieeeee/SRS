#pragma once

#include <memory>

#include "srs_protocol_socket.h"
#include "http/srs_protocol_http_session.h"
#include "srs_server_conn.h"
#include "srs_server_source_manager.h"

class SrsHttpConn : public ISrsConn
{
public:
    SrsHttpConn(std::shared_ptr<ISrsProtocolReadWriter> io);
    ~SrsHttpConn() override;

    srs_error_t start() override;

    void stop(const std::string& reason) override;

    const std::string& get_id() override;

    const std::string& desc() override;

private:
    void loop() override;
    void flv_loop(SrsHttpRequest* request);
    void hls_loop(SrsHttpRequest* request);

private:
    std::shared_ptr<ISrsProtocolReadWriter> _io;
    std::string                             _id;
    std::unique_ptr<SrsCoroutine>           _coro;

    std::unique_ptr<SrsHttpParser>          _parser;
    std::unique_ptr<ISrsHttpHandler>        _handler;
};