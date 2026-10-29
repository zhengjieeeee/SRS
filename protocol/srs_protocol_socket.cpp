#include <errno.h>
#include <string.h>
#include <unistd.h>

#include "srs_protocol_socket.h"
#include "srs_kernel_log.h"

#include "3rdparty/St_Coroutine/inc/st_io.h"

SrsSocket::SrsSocket(int fd, const std::string& coro_id)
    : _fd(fd)
    , _coro_id(coro_id)
    , _recv_timeout(0)
    , _send_timeout(0)
    , _recv_bytes(0)
    , _send_bytes(0)
{
}

SrsSocket::~SrsSocket()
{
    if (_fd != -1) {
        ::close(_fd);
        _fd = -1;
    }
}

srs_error_t SrsSocket::read(void* buf, size_t size, ssize_t* nread)
{
    ssize_t n = St_Coroutine::st_io_recv(_fd, buf, size, _recv_timeout > 0 ? static_cast<uint64_t>(_recv_timeout) : 0);
    if (n < 0) {
        return srs_error_new(errno == ETIMEDOUT ? NET_TIMEOUT : NET_READ_FAILED, _coro_id,
                             "SrsSocket recv failed, fd:%d, error:%s", _fd, strerror(errno));
    }
    if (n == 0) {
        return srs_error_new(NET_CLOSED, _coro_id, "SrsSocket peer closed, fd:%d", _fd);
    }

    *nread = n;
    _recv_bytes += n;

    return SRS_SUCCESS;
}

srs_error_t SrsSocket::read_fully(void* buf, size_t size, ssize_t* nread)
{
    ssize_t n = St_Coroutine::st_io_recv_fully(_fd, buf, size, _recv_timeout > 0 ? static_cast<uint64_t>(_recv_timeout) : 0);
    if (n < 0) {
        return srs_error_new(errno == ETIMEDOUT ? NET_TIMEOUT : NET_READ_FAILED, _coro_id,
                             "SrsSocket recv fully failed, fd:%d, size:%zu, error:%s", _fd, size, strerror(errno));
    }
    if (static_cast<size_t>(n) < size) {
        return srs_error_new(NET_CLOSED, _coro_id, "SrsSocket peer closed, fd:%d, expect:%zu, actual:%zd", _fd, size, n);
    }

    *nread = n;
    _recv_bytes += n;

    return SRS_SUCCESS;
}

srs_error_t SrsSocket::write(void* buf, size_t size, ssize_t* nwrite)
{
    ssize_t n = St_Coroutine::st_io_send(_fd, buf, size, _send_timeout > 0 ? static_cast<uint64_t>(_send_timeout) : 0);
    if (n <= 0) {
        return srs_error_new(errno == ETIMEDOUT ? NET_TIMEOUT : NET_WRITE_FAILED, _coro_id,
                             "SrsSocket send failed, fd:%d, error:%s", _fd, strerror(errno));
    }

    *nwrite = n;
    _send_bytes += n;

    return SRS_SUCCESS;
}

void SrsSocket::set_recv_timeout(int64_t tm)
{
    _recv_timeout = tm;
}

int64_t SrsSocket::get_recv_timeout()
{
    return _recv_timeout;
}

void SrsSocket::set_send_timeout(int64_t tm)
{
    _send_timeout = tm;
}

int64_t SrsSocket::get_send_timeout()
{
    return _send_timeout;
}

int64_t SrsSocket::get_recv_bytes()
{
    return _recv_bytes;
}

int64_t SrsSocket::get_send_bytes()
{
    return _send_bytes;
}
