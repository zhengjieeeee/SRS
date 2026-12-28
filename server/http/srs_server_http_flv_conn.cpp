#include "srs_core_util.h"
#include "srs_server_http_flv_conn.h"
#include "srs_server_log.h"

SrsHttpFlvConn::SrsHttpFlvConn(std::shared_ptr<ISrsProtocolReadWriter> io)
    : _io(io)
    , _id(generate_id(4))
    , _coro(nullptr)
    , _recv_coro(nullptr)
    , _parser(nullptr)
    , _server(nullptr)
    , _msg_for_yield(0)
{
}

SrsHttpFlvConn::~SrsHttpFlvConn()
{
}

srs_error_t SrsHttpFlvConn::start()
{
    srs_error_t err = SRS_SUCCESS;

    _coro = std::make_unique<SrsCoroutine>("http-flv-conn");
    if ((err = _coro->start(std::bind(&SrsHttpFlvConn::loop, this))) != SRS_SUCCESS) {
        return srs_error_wrap(err, COROUTINE_START_FAILED, "start coroutine failed");
    }

    return err;
}

void SrsHttpFlvConn::stop(const std::string& reason)
{
    if (_recv_coro) {
        _recv_coro->stop(reason);
    }

    if (_coro) {
        _coro->stop(reason);
    }
}

const std::string& SrsHttpFlvConn::get_id()
{
    return _id;
}

const std::string& SrsHttpFlvConn::desc()
{
    return _id;
}

void SrsHttpFlvConn::loop()
{
    _parser = std::make_unique<SrsHttpParser>(_io);
    _server = std::make_unique<SrsHttpFlvServer>(_io);

    SrsHttpRequest* request = nullptr;
    srs_error_t err = _parser->recv_request(&request);
    if (err != SRS_SUCCESS) {
        if (SrsError::root_error_code(err) == NET_CLOSED) {
            LOG_TRACE_SERVER("client closed during http-flv identify, coro id:%s", _coro->get_id().c_str());
        } else {
            LOG_ERROR_SERVER("receive http-flv request failed, coro id:%s, desc:%s",
                             _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
        }
        _global_resource_manager->remove(this);
        return;
    }

    if ((err = on_request(request)) != SRS_SUCCESS) {
        delete request;
        LOG_ERROR_SERVER("http-flv on_request failed, coro id:%s, desc:%s",
                         _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
        _global_resource_manager->remove(this);
        return;
    }

    delete request;

    if ((err = _server->send_header()) != SRS_SUCCESS) {
        LOG_ERROR_SERVER("send http-flv header failed, coro id:%s, desc:%s",
                         _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
        _global_resource_manager->remove(this);
        return;
    }

    _recv_coro = std::make_unique<SrsCoroutine>("http-flv-recv");
    if ((err = _recv_coro->start(std::bind(&SrsHttpFlvConn::recv_loop, this))) != SRS_SUCCESS) {
        LOG_ERROR_SERVER("start http-flv receive coroutine failed, coro id:%s, desc:%s",
                         _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
        _global_resource_manager->remove(this);
        return;
    }

    std::vector<SrsMediaPacket*> msgs;
    while (true) {
        if ((err = _coro->pull()) != SRS_SUCCESS) {
            LOG_TRACE_SERVER("http-flv loop interrupt, coro id:%s, desc:%s",
                             _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            break;
        }

        if ((err = _recv_coro->pull()) != SRS_SUCCESS) {
            LOG_TRACE_SERVER("http-flv receive coroutine finished, coro id:%s, desc:%s",
                             _recv_coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            break;
        }

        if ((err = _consumer->dump_packets(msgs, 15)) != SRS_SUCCESS) {
            LOG_TRACE_SERVER("http-flv dump packets failed, coro id:%s, desc:%s",
                             _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            break;
        }

        if (msgs.empty()) {
            _coro->yeild();
            continue;
        }

        if ((err = _server->send_and_free_messages(msgs)) != SRS_SUCCESS) {
            LOG_ERROR_SERVER("http-flv send message failed, coro id:%s, desc:%s",
                             _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            break;
        }

        if (++_msg_for_yield >= 15) {
            _msg_for_yield = 0;
            _coro->yeild();
        }
    }

    if (_recv_coro->pull() == SRS_SUCCESS) {
        _recv_coro->stop("flv loop finished");
    }

    LOG_TRACE_SERVER("flv loop finished, coro id:%s", _coro->get_id().c_str());
    _global_resource_manager->remove(this);
}

void SrsHttpFlvConn::recv_loop()
{
    LOG_TRACE_SERVER("start http-flv receive loop, coro id:%s", _recv_coro->get_id().c_str());

    char data[512];
    srs_error_t err = SRS_SUCCESS;

    while (true) {
        if ((err = _recv_coro->pull()) != SRS_SUCCESS) {
            LOG_TRACE_SERVER("http-flv receive loop interrupt, coro id:%s, desc:%s",
                             _recv_coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            break;
        }

        ssize_t nread = 0;
        if ((err = _io->read(data, sizeof(data), &nread)) != SRS_SUCCESS) {
            if (SrsError::root_error_code(err) == NET_CLOSED) {
                _recv_coro->stop("client closed");
                LOG_TRACE_SERVER("client closed during http-flv receive, coro id:%s", _recv_coro->get_id().c_str());
            } else {
                LOG_ERROR_SERVER("http-flv receive failed, coro id:%s, desc:%s",
                                 _recv_coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            }

            if (_coro->pull() == SRS_SUCCESS) {
                _coro->stop("http-flv receive failed");
            }
            break;
        }
    }

    LOG_TRACE_SERVER("http-flv receive loop finished, coro id:%s", _recv_coro->get_id().c_str());
}

srs_error_t SrsHttpFlvConn::on_request(const SrsHttpRequest* request)
{
    if (!request) {
        return srs_error_new(NULL_PTR, "request is nullptr");
    }

    if (!request->is_get()) {
        return srs_error_new(HTTP_VAILD_REQUEST, "request is not get method");
    }

    const std::string suffix = ".flv";
    const std::string& path = request->_path;

    if (path.size() <= suffix.size()
        || path.compare(path.size() - suffix.size(), suffix.size(), suffix) != 0) {
        return srs_error_new(HTTP_PARSE_FAILED, "invalid http-flv path:%s", path.c_str());
    }

    size_t begin = path.front() == '/' ? 1 : 0;
    size_t length = path.size() - suffix.size() - begin;
    _stream_key = path.substr(begin, length);

    if (_stream_key.empty()) {
        return srs_error_new(HTTP_PARSE_FAILED, "empty stream key, path:%s", path.c_str());
    }

    srs_error_t err = _global_source_manager->fetch_or_create(_stream_key, _source);
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, START_FAILED, "fetch or create source failed, stream_key:%s", _stream_key.c_str());
    }

    if ((err = _source->create_consumer(_consumer)) != SRS_SUCCESS) {
        return srs_error_wrap(err, START_FAILED, "create consumer failed, stream_key:%s", _stream_key.c_str());
    }

    return SRS_SUCCESS;
}
