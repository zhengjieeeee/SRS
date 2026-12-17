#include "http/hls/srs_protocol_hls_handler.h"

#include <utility>

SrsHlsHandler::SrsHlsHandler(std::shared_ptr<ISrsProtocolReadWriter> io)
    : ISrsHttpHandler(std::move(io))
{
}

srs_error_t SrsHlsHandler::on_request(const SrsHttpRequest*)
{
    return srs_error_new(NOT_INIT, "hls on_request is not implemented");
}
