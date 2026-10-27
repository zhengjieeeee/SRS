#include <assert.h>

#include "3rdparty/St_Coroutine/inc/st_io.h"

#include "srs_server_listener.h"
#include "srs_server_log.h"

SrsTcpListener::SrsTcpListener(const std::string& name, std::shared_ptr<ISrsTcpHandler> handler)
    : _listen_fd(-1)
    , _ip("")
    , _port(-1)
    , _name(name)
    , _handler(handler)
    , _coro(nullptr)
{
}

void SrsTcpListener::loop()
{
    assert(_handler != nullptr);

    LOG_TRACE_SERVER("SrsTcpListener is running, name:%s, coro id:%s", _name.c_str(), _coro->get_id());

    while (true) {
        srs_error_t err = _coro->pull();
        if (err != SRS_SUCCESS) {
            LOG_TRACE_SERVER("SrsTcpListener loop stop, name:%s, desc:%s", _name.c_str(), SrsError::desc_all(err).c_str());
            srs_error_free(err);
            break;
        }

        // listen
    }
    
    LOG_TRACE_SERVER("SrsTcpListener exit, name:%s", _name.c_str());
}

void SrsTcpListener::stop()
{
    if (!_coro)
        return;

    _coro->stop();
}

srs_error_t SrsTcpListener::listen()
{
    srs_error_t err = SRS_SUCCESS;

    if (_coro) {
        return srs_error_new(COROUTINE_START_FAILED, _coro->get_id(), 
                             "SrsTcpListener coro is not nullptr, name:%s", _name.c_str());
    }

    if (_listen_fd != -1) {
        return srs_error_new(NET_INIT_FAILED, -1, "SrsTcpListener listen fd is not null, _name:%s", _name.c_str());
    }

    // listen fd

    _coro = std::make_unique<SrsCoroutine>(_name);
    err = _coro->start(std::bind(&SrsTcpListener::loop, this));
    if (err != SRS_SUCCESS) {
        return SrsError::wrap(err, COROUTINE_START_FAILED, _coro->get_id(), 
                              "SrsTcpListener start the coro failed, name%s",
                               _name.c_str());
    }

    return err;
}

void SrsTcpListener::set_endpoint(const std::string& ip, int port)
{
    _ip = ip;
    _port = port;
}

void SrsTcpListener::close()
{
    stop();

    if (_listen_fd != -1) {
        ::close(_listen_fd);
        _listen_fd = -1;
    }
}