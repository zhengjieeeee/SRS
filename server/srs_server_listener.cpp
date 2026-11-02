#include <assert.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "3rdparty/St_Coroutine/inc/st_io.h"

#include "srs_kernel_buffer.h"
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

    LOG_TRACE_SERVER("SrsTcpListener loop start, name:%s, coro id:%s", _name.c_str(), _coro->get_id().c_str());

    srs_error_t err = SRS_SUCCESS;

    while (true) {
        err = _coro->pull();
        if (err != SRS_SUCCESS) {
            LOG_TRACE_SERVER("SrsTcpListener loop interrupt, name:%s, desc:%s", _name.c_str(), SrsError::desc_all(err).c_str());
            srs_error_free(err);
            break;
        }

        int fd = St_Coroutine::st_io_accept(_listen_fd);
        if (fd < 0) {
            int accept_errno = errno;
            LOG_WARN_SERVER("SrsTcpListener accept failed, name:%s, error:%s",
                            _name.c_str(), strerror(accept_errno));
            continue;
        }

        err = _handler->on_tcp_client(this, fd);
        if (err != SRS_SUCCESS) {
            LOG_WARN_SERVER("SrsTcpListener handle client failed, name:%s, desc:%s",
                            _name.c_str(), SrsError::desc_all(err).c_str());
            srs_error_free(err);
            ::close(fd);
        }
    }
    
    LOG_TRACE_SERVER("SrsTcpListener loop stop, name:%s", _name.c_str());
}

void SrsTcpListener::stop(const std::string& reason)
{
    if (!_coro)
        return;

    _coro->stop(reason);
}

srs_error_t SrsTcpListener::listen()
{
    srs_error_t err = SRS_SUCCESS;

    if (_coro) {
        return srs_error_new(COROUTINE_START_FAILED, _coro->get_id(), 
                             "SrsTcpListener coro is not nullptr, name:%s", _name.c_str());
    }

    if (_listen_fd != -1) {
        return srs_error_new(NET_INIT_FAILED, "", "SrsTcpListener listen fd is not null, _name:%s", _name.c_str());
    }

    if (_port <= 0 || _port > 65535) {
        return srs_error_new(NET_INIT_FAILED, "", "SrsTcpListener invalid port:%d, name:%s", _port, _name.c_str());
    }

    _listen_fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (_listen_fd == -1) {
        return srs_error_new(NET_INIT_FAILED, "", "SrsTcpListener create socket failed, name:%s, error:%s",
                             _name.c_str(), strerror(errno));
    }

    int reuse = 1;
    if (setsockopt(_listen_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) == -1) {
        err = srs_error_new(NET_INIT_FAILED, "", "SrsTcpListener setsockopt SO_REUSEADDR failed, name:%s, error:%s",
                            _name.c_str(), strerror(errno));
        ::close(_listen_fd);
        _listen_fd = -1;
        return err;
    }

    int flags = fcntl(_listen_fd, F_GETFL, 0);
    if (flags == -1 || fcntl(_listen_fd, F_SETFL, flags | O_NONBLOCK) == -1) {
        err = srs_error_new(NET_INIT_FAILED, "", "SrsTcpListener set non-block failed, name:%s, error:%s",
                            _name.c_str(), strerror(errno));
        ::close(_listen_fd);
        _listen_fd = -1;
        return err;
    }

    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(_port);
    if (_ip.empty()) {
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
    } else if (inet_pton(AF_INET, _ip.c_str(), &addr.sin_addr) != 1) {
        err = srs_error_new(NET_INIT_FAILED, "", "SrsTcpListener invalid ip:%s, name:%s", _ip.c_str(), _name.c_str());
        ::close(_listen_fd);
        _listen_fd = -1;
        return err;
    }

    if (::bind(_listen_fd, (sockaddr*)&addr, sizeof(addr)) == -1) {
        err = srs_error_new(NET_INIT_FAILED, "", "SrsTcpListener bind %s:%d failed, name:%s, error:%s",
                            _ip.c_str(), _port, _name.c_str(), strerror(errno));
        ::close(_listen_fd);
        _listen_fd = -1;
        return err;
    }

    const int backlog = 1024;
    if (::listen(_listen_fd, backlog) == -1) {
        err = srs_error_new(NET_INIT_FAILED, "", "SrsTcpListener listen %s:%d failed, name:%s, error:%s",
                            _ip.c_str(), _port, _name.c_str(), strerror(errno));
        ::close(_listen_fd);
        _listen_fd = -1;
        return err;
    }

    _coro = std::make_unique<SrsCoroutine>(_name);
    err = _coro->start(std::bind(&SrsTcpListener::loop, this));
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, COROUTINE_START_FAILED, _coro->get_id(), 
                              "SrsTcpListener start the coro failed, name%s",
                               _name.c_str());
    }

    LOG_TRACE_SERVER("SrsTcpListener listen success, name:%s, endpoint:%s:%d", _name.c_str(), _ip.c_str(), _port);

    return err;
}

void SrsTcpListener::set_endpoint(const std::string& ip, int port)
{
    _ip = ip;
    _port = port;
}

void SrsTcpListener::close()
{
    stop("SrsTcpListener close");

    if (_listen_fd != -1) {
        ::close(_listen_fd);
        _listen_fd = -1;
    }
}

std::string SrsTcpListener::name()
{
    return _name;
}

static const size_t SRS_UDP_RECV_BUFFER_SIZE = 2048;

SrsUdpListener::SrsUdpListener(const std::string& name, std::shared_ptr<ISrsUdpHandler> handler)
    : _listen_fd(-1)
    , _ip("")
    , _port(-1)
    , _name(name)
    , _handler(handler)
    , _coro(nullptr)
    , _buf(SRS_UDP_RECV_BUFFER_SIZE)
{
}

void SrsUdpListener::loop()
{
    assert(_handler != nullptr);

    LOG_TRACE_SERVER("SrsUdpListener is running, name:%s, coro id:%s", _name.c_str(), _coro->get_id().c_str());

    while (true) {
        srs_error_t err = _coro->pull();
        if (err != SRS_SUCCESS) {
            LOG_TRACE_SERVER("SrsUdpListener loop stop, name:%s, desc:%s", _name.c_str(), SrsError::desc_all(err).c_str());
            srs_error_free(err);
            break;
        }

        _buf.clear();

        sockaddr_storage from;
        socklen_t fromlen = sizeof(from);
        ssize_t nread = St_Coroutine::st_io_recvfrom(_listen_fd, _buf.begin_write(), _buf.writeable_bytes(),
                                                     (sockaddr*)&from, &fromlen);
        if (nread < 0) {
            int recv_errno = errno;
            LOG_WARN_SERVER("SrsUdpListener recvfrom failed, name:%s, error:%s",
                            _name.c_str(), strerror(recv_errno));
            continue;
        }
        if ((size_t)nread == _buf.writeable_bytes()) {
            LOG_WARN_SERVER("SrsUdpListener packet maybe truncated, name:%s, size:%zd, capacity:%zu",
                            _name.c_str(), nread, _buf.capacity());
        }
        _buf.written_bytes(nread);

        err = _handler->on_udp_packet((const sockaddr*)&from, fromlen, _buf.begin_read(), _buf.readable_bytes());
        if (err != SRS_SUCCESS) {
            LOG_WARN_SERVER("SrsUdpListener handle packet failed, name:%s, desc:%s",
                            _name.c_str(), SrsError::desc_all(err).c_str());
            srs_error_free(err);
        }
    }

    LOG_TRACE_SERVER("SrsUdpListener exit, name:%s", _name.c_str());
}

void SrsUdpListener::stop(const std::string& reason)
{
    if (!_coro)
        return;

    _coro->stop(reason);
}

srs_error_t SrsUdpListener::listen()
{
    srs_error_t err = SRS_SUCCESS;

    if (_coro) {
        return srs_error_new(COROUTINE_START_FAILED, _coro->get_id(),
                             "SrsUdpListener coro is not nullptr, name:%s", _name.c_str());
    }

    if (_listen_fd != -1) {
        return srs_error_new(NET_INIT_FAILED, "", "SrsUdpListener listen fd is not null, _name:%s", _name.c_str());
    }

    if (_port <= 0 || _port > 65535) {
        return srs_error_new(NET_INIT_FAILED, "", "SrsUdpListener invalid port:%d, name:%s", _port, _name.c_str());
    }

    _listen_fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (_listen_fd == -1) {
        return srs_error_new(NET_INIT_FAILED, "", "SrsUdpListener create socket failed, name:%s, error:%s",
                             _name.c_str(), strerror(errno));
    }

    int reuse = 1;
    if (setsockopt(_listen_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) == -1) {
        err = srs_error_new(NET_INIT_FAILED, "", "SrsUdpListener setsockopt SO_REUSEADDR failed, name:%s, error:%s",
                            _name.c_str(), strerror(errno));
        ::close(_listen_fd);
        _listen_fd = -1;
        return err;
    }

    int flags = fcntl(_listen_fd, F_GETFL, 0);
    if (flags == -1 || fcntl(_listen_fd, F_SETFL, flags | O_NONBLOCK) == -1) {
        err = srs_error_new(NET_INIT_FAILED, "", "SrsUdpListener set non-block failed, name:%s, error:%s",
                            _name.c_str(), strerror(errno));
        ::close(_listen_fd);
        _listen_fd = -1;
        return err;
    }

    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((uint16_t)_port);
    if (_ip.empty()) {
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
    } else if (inet_pton(AF_INET, _ip.c_str(), &addr.sin_addr) != 1) {
        err = srs_error_new(NET_INIT_FAILED, "", "SrsUdpListener invalid ip:%s, name:%s", _ip.c_str(), _name.c_str());
        ::close(_listen_fd);
        _listen_fd = -1;
        return err;
    }

    if (::bind(_listen_fd, (sockaddr*)&addr, sizeof(addr)) == -1) {
        err = srs_error_new(NET_INIT_FAILED, "", "SrsUdpListener bind %s:%d failed, name:%s, error:%s",
                            _ip.c_str(), _port, _name.c_str(), strerror(errno));
        ::close(_listen_fd);
        _listen_fd = -1;
        return err;
    }

    LOG_TRACE_SERVER("SrsUdpListener listen ok, name:%s, endpoint:%s:%d", _name.c_str(), _ip.c_str(), _port);

    _coro = std::make_unique<SrsCoroutine>(_name);
    err = _coro->start(std::bind(&SrsUdpListener::loop, this));
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, COROUTINE_START_FAILED, _coro->get_id(),
                              "SrsUdpListener start the coro failed, name:%s",
                               _name.c_str());
    }

    return err;
}

void SrsUdpListener::set_endpoint(const std::string& ip, int port)
{
    _ip = ip;
    _port = port;
}

void SrsUdpListener::close()
{
    stop("SrsUdpListener close");

    if (_listen_fd != -1) {
        ::close(_listen_fd);
        _listen_fd = -1;
    }
}

std::string SrsUdpListener::name()
{
    return _name;
}