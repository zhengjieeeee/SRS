#include "http/http-flv/srs_protocol_http-flv_handler.h"

#include <utility>

SrsHttpFlvHandler::SrsHttpFlvHandler(std::shared_ptr<ISrsProtocolReadWriter> io)
    : ISrsHttpHandler(std::move(io))
{
}

SrsHttpFlvHandler::~SrsHttpFlvHandler()
{
}

srs_error_t SrsHttpFlvHandler::on_request(const SrsHttpRequest*)
{
    return srs_error_new(NOT_INIT, "http-flv on_request is not implemented");
}
