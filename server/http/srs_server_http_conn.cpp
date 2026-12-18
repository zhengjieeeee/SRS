#include "srs_core_util.h"
#include "http/http-flv/srs_protocol_http-flv_handler.h"
#include "http/hls/srs_protocol_hls_handler.h"
#include "srs_server_http_conn.h"
#include "srs_server_log.h"

SrsHttpConn::SrsHttpConn(std::shared_ptr<ISrsProtocolReadWriter> io)
    : _io(io)
    , _id(generate_id(4))
    , _coro(nullptr)
    , _parser(nullptr)
    , _handler(nullptr)
{
}

SrsHttpConn::~SrsHttpConn()
{
}

srs_error_t SrsHttpConn::start()
{
    srs_error_t err = SRS_SUCCESS;

    _coro = std::make_unique<SrsCoroutine>("http-conn");
    if ((err = _coro->start(std::bind(&SrsHttpConn::loop, this))) != SRS_SUCCESS) {
        return srs_error_wrap(err, COROUTINE_START_FAILED, "start coroutine failed");
    }

    return err;
}

void SrsHttpConn::stop(const std::string& reason)
{
    if (_coro) {
        _coro->stop(reason);
    }
}

const std::string& SrsHttpConn::get_id()
{
    return _id;
}

const std::string& SrsHttpConn::desc()
{
    return _id;
}

void SrsHttpConn::loop()
{
    srs_error_t err = SRS_SUCCESS;

    _parser = std::make_unique<SrsHttpParser>(_io);

    SrsHttpConnType type = SrsHttpConnType::Unknown;
    SrsHttpRequest* request = nullptr;

    if ((err = _parser->identify_client(type, &request)) != SRS_SUCCESS) {
        LOG_ERROR_SERVER("http parser identify failed, coro id:%s, desc:%s", _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
        return;
    }

    if (type == SrsHttpConnType::FLV) {
        _handler = std::make_unique<SrsHttpFlvHandler>(_io);
        flv_loop(request);
    } else if (type == SrsHttpConnType::HLS) {
        _handler = std::make_unique<SrsHlsHandler>(_io);
        hls_loop(request);
    } else {
        LOG_ERROR_SERVER("unknown http type, coro id:%s", _coro->get_id().c_str());
        return;
    }
}

void SrsHttpConn::flv_loop(SrsHttpRequest* request)
{
    LOG_TRACE_SERVER("start flv loop, coro id:%s", _coro->get_id().c_str());

    srs_error_t err = SRS_SUCCESS;

    if ((err = _handler->on_request(request)) != SRS_SUCCESS) {
        LOG_ERROR_SERVER("http handler on_request failed, coro id:%s, desc:%s", _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
        return;
    }

    delete request;

    while (true)
    {

    }
    
    LOG_TRACE_SERVER("flv loop finished, coro id:%s", _coro->get_id().c_str());
}

void SrsHttpConn::hls_loop(SrsHttpRequest* request)
{
    LOG_TRACE_SERVER("start hls loop, coro id:%s", _coro->get_id().c_str());

    srs_error_t err = SRS_SUCCESS;

    while (true) {
        if ((err = _coro->pull()) != SRS_SUCCESS) {
            delete request;
            break;
        }

        if ((err = _handler->on_request(request)) != SRS_SUCCESS) {
            delete request;
            LOG_ERROR_SERVER("");
            break;
        }

        delete request;
        request = nullptr;

        if ((err = _parser->recv_request(&request)) != SRS_SUCCESS) {
            delete request;
            LOG_ERROR_SERVER("");
            break;
        }
    }

    LOG_TRACE_SERVER("hls loop finished, coro id:%s", _coro->get_id().c_str());
}
