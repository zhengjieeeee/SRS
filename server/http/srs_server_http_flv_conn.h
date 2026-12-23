#pragma once

#include <memory>
#include <string>

#include "srs_protocol_socket.h"
#include "http/srs_protocol_http_session.h"
#include "http/srs_protocol_http-flv_stack.h"
#include "srs_server_conn.h"
#include "srs_server_source_manager.h"

class SrsHttpFlvConn : public ISrsConn
{
public:
    SrsHttpFlvConn(std::shared_ptr<ISrsProtocolReadWriter> io);
    ~SrsHttpFlvConn() override;

    srs_error_t start() override;

    void stop(const std::string& reason) override;

    const std::string& get_id() override;

    const std::string& desc() override;

private:
    void loop() override;
    void recv_loop();
    srs_error_t on_request(const SrsHttpRequest* request);

private:
    std::shared_ptr<ISrsProtocolReadWriter> _io;
    std::string                             _id;
    std::string                             _stream_key;
    std::unique_ptr<SrsCoroutine>           _coro;
    std::unique_ptr<SrsCoroutine>           _recv_coro;
    std::unique_ptr<SrsHttpParser>          _parser;
    std::unique_ptr<SrsHttpFlvServer>       _server;
    std::shared_ptr<SrsLiveSource>          _source;
    std::shared_ptr<SrsLiveConsumer>        _consumer;

    uint8_t                                 _msg_for_yield;
};
