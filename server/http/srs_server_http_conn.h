#pragma once

#include <memory>

#include "srs_protocol_socket.h"
#include "srs_server_conn.h"
#include "srs_server_source.h"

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
};