#include "http/srs_protocol_http_session.h"

SrsHttpParser::SrsHttpParser(std::shared_ptr<ISrsProtocolReader> io)
    : _io(io)
    , _in_buffer(2 * 1024)
{
    llhttp_settings_init(&_http_settings);
    llhttp_init(&_http, HTTP_REQUEST, &_http_settings);
    _http.data = this;
}

srs_error_t SrsHttpParser::identify_client(SrsHttpConnType&, SrsHttpRequest** request)
{
    return srs_error_new(NOT_INIT, "http parser identify_client is not implemented");
}

srs_error_t SrsHttpParser::recv_request(SrsHttpRequest** request)
{
    srs_error_t err = SRS_SUCCESS;

    if ((err = _in_buffer.recv(_io.get(), _in_buffer.capacity())) != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FAILED, "recv request failed");
    }

    // todo
    return err;
}

ISrsHttpHandler::ISrsHttpHandler(std::shared_ptr<ISrsProtocolWriter> io)
    : _io(io)
{
}
