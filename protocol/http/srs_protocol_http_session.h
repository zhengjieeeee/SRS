#pragma once


#include <memory>

#include "srs_kernel_error.h"
#include "srs_protocol_io.h"

enum class SrsHttpConnType
{   
    Unknown,
    FLV,
    HLS
};  

class SrsHttpRequest
{
public:

};

class SrsHttpParser
{
public:
    SrsHttpParser(std::shared_ptr<ISrsProtocolReadWriter> io);

    srs_error_t identify_client(SrsHttpConnType& type, SrsHttpRequest** request);

    srs_error_t recv_request(SrsHttpRequest** req);

private:
    std::shared_ptr<ISrsProtocolReadWriter> _io;
};

class ISrsHttpHandler
{
public:
    ISrsHttpHandler(std::shared_ptr<ISrsProtocolReadWriter> io);
    virtual ~ISrsHttpHandler() = default;

    virtual srs_error_t on_request(const SrsHttpRequest* request) = 0;

protected:
    std::shared_ptr<ISrsProtocolReadWriter> _io;
};