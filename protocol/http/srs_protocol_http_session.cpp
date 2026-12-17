#include "http/srs_protocol_http_session.h"

#include <utility>

SrsHttpParser::SrsHttpParser(std::shared_ptr<ISrsProtocolReadWriter> io)
    : _io(std::move(io))
{
}

srs_error_t SrsHttpParser::identify_client(SrsHttpConnType&, SrsHttpRequest**)
{
    return srs_error_new(NOT_INIT, "http parser identify_client is not implemented");
}

srs_error_t SrsHttpParser::recv_request(SrsHttpRequest**)
{
    return srs_error_new(NOT_INIT, "http parser recv_request is not implemented");
}

ISrsHttpHandler::ISrsHttpHandler(std::shared_ptr<ISrsProtocolReadWriter> io)
    : _io(std::move(io))
{
}
