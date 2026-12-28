#include "srs_core_util.h"
#include "srs_server_hls_conn.h"
#include "srs_server_log.h"

SrsHlsConn::SrsHlsConn(std::shared_ptr<ISrsProtocolReadWriter> io)
    : _io(io)
    , _id(generate_id(4))
    , _coro(nullptr)
    , _parser(nullptr)
{
}

SrsHlsConn::~SrsHlsConn()
{
}

srs_error_t SrsHlsConn::start()
{
    srs_error_t err = SRS_SUCCESS;

    _coro = std::make_unique<SrsCoroutine>("hls-conn");
    if ((err = _coro->start(std::bind(&SrsHlsConn::loop, this))) != SRS_SUCCESS) {
        return srs_error_wrap(err, COROUTINE_START_FAILED, "start coroutine failed");
    }

    return err;
}

void SrsHlsConn::stop(const std::string& reason)
{
    if (_coro) {
        _coro->stop(reason);
    }
}

const std::string& SrsHlsConn::get_id()
{
    return _id;
}

const std::string& SrsHlsConn::desc()
{
    return _id;
}

void SrsHlsConn::loop()
{
    _parser = std::make_unique<SrsHttpParser>(_io);

    while (true) {
        srs_error_t err = _coro->pull();
        if (err != SRS_SUCCESS) {
            LOG_TRACE_SERVER("hls loop interrupt, coro id:%s, desc:%s",
                             _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            break;
        }

        SrsHttpRequest* request = nullptr;
        if ((err = _parser->recv_request(&request)) != SRS_SUCCESS) {
            if (SrsError::root_error_code(err) == NET_CLOSED) {
                LOG_TRACE_SERVER("client closed while receiving hls request, coro id:%s", _coro->get_id().c_str());
            } else {
                LOG_ERROR_SERVER("receive hls request failed, coro id:%s, desc:%s",
                                 _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            }
            break;
        }

        if ((err = on_request(request)) != SRS_SUCCESS) {
            delete request;
            LOG_ERROR_SERVER("hls on_request failed, coro id:%s, desc:%s",
                             _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            break;
        }

        bool keep_alive = request->_keep_alive;
        delete request;

        if (!keep_alive) {
            break;
        }
    }

    LOG_TRACE_SERVER("hls loop finished, coro id:%s", _coro->get_id().c_str());
    _global_resource_manager->remove(this);
}

srs_error_t SrsHlsConn::on_request(const SrsHttpRequest* request)
{
    if (!request) {
        return srs_error_new(NULL_PTR, "request is nullptr");
    }

    if (!request->is_get()) {
        return srs_error_new(HTTP_VAILD_REQUEST, "request is not get method");
    }

    if (request->_path.empty()) {
        return srs_error_new(HTTP_PARSE_FAILED, "hls request path is empty");
    }

    // todo: Resolve request->_path and send the playlist or segment.
    return SRS_SUCCESS;
}
