#include <errno.h>
#include <string.h>
#include <unistd.h>

#include "srs_protocol_socket.h"
#include "srs_kernel_log.h"

#include "3rdparty/St_Coroutine/inc/st_io.h"

SrsSocket::SrsSocket(int fd)
    : _fd(fd)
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
    if (nread) {
        *nread = n > 0 ? n : 0;
    }

    if (n < 0) {
        if (is_timeout_error(errno)) {
            return srs_error_new(NET_TIMEOUT, "recv timeout, fd:%d, error:%s", _fd, strerror(errno));
        }
        if (is_closed_error(errno)) {
            return srs_error_new(NET_CLOSED, "connection closed, fd:%d, error:%s", _fd, strerror(errno));
        }
        return srs_error_new(NET_READ_FAILED, "recv failed, fd:%d, error:%s", _fd, strerror(errno));
    }
    if (n == 0) {
        return srs_error_new(NET_CLOSED, "peer closed, fd:%d", _fd);
    }

    _recv_bytes += n;

    return SRS_SUCCESS;
}

srs_error_t SrsSocket::read_fully(void* buf, size_t size, ssize_t* nread)
{
    ssize_t n = St_Coroutine::st_io_recv_fully(_fd, buf, size, _recv_timeout > 0 ? static_cast<uint64_t>(_recv_timeout) : 0);
    if (nread) {
        *nread = n > 0 ? n : 0;
    }

    if (n < 0) {
        if (is_timeout_error(errno)) {
            return srs_error_new(NET_TIMEOUT, "recv fully timeout, fd:%d, size:%zu, error:%s", _fd, size, strerror(errno));
        }
        if (is_closed_error(errno)) {
            return srs_error_new(NET_CLOSED, "connection closed, fd:%d, size:%zu, error:%s", _fd, size, strerror(errno));
        }
        return srs_error_new(NET_READ_FAILED, "recv fully failed, fd:%d, size:%zu, error:%s", _fd, size, strerror(errno));
    }
    if (static_cast<size_t>(n) < size) {
        return srs_error_new(NET_CLOSED, "peer closed, fd:%d, expect:%zu, actual:%zd", _fd, size, n);
    }

    _recv_bytes += n;

    return SRS_SUCCESS;
}

srs_error_t SrsSocket::write(void* buf, size_t size, ssize_t* nwrite)
{
    ssize_t n = St_Coroutine::st_io_send(_fd, buf, size, _send_timeout > 0 ? static_cast<uint64_t>(_send_timeout) : 0);
    if (nwrite) {
        *nwrite = n > 0 ? n : 0;
    }

    if (n <= 0) {
        if (n < 0 && is_timeout_error(errno)) {
            return srs_error_new(NET_TIMEOUT, "send timeout, fd:%d, error:%s", _fd, strerror(errno));
        }
        if (n == 0) {
            return srs_error_new(NET_CLOSED, "peer closed, fd:%d", _fd);
        }
        if (is_closed_error(errno)) {
            return srs_error_new(NET_CLOSED, "connection closed, fd:%d, error:%s", _fd, strerror(errno));
        }
        return srs_error_new(NET_WRITE_FAILED, "send failed, fd:%d, error:%s", _fd, strerror(errno));
    }

    _send_bytes += n;

    return SRS_SUCCESS;
}

srs_error_t SrsSocket::write_fully(void* buf, size_t size, ssize_t* nwrite)
{
    ssize_t n = St_Coroutine::st_io_send_fully(_fd, buf, size,
        _send_timeout > 0 ? static_cast<uint64_t>(_send_timeout) : 0);
    if (nwrite) {
        *nwrite = n > 0 ? n : 0;
    }

    if (n < 0) {
        if (is_timeout_error(errno)) {
            return srs_error_new(NET_TIMEOUT, "send fully timeout, fd:%d, error:%s", _fd, strerror(errno));
        }
        if (is_closed_error(errno)) {
            return srs_error_new(NET_CLOSED, "connection closed, fd:%d, error:%s", _fd, strerror(errno));
        }
        return srs_error_new(NET_WRITE_FAILED, "send fully failed, fd:%d, error:%s", _fd, strerror(errno));
    }
    if (static_cast<size_t>(n) < size) {
        return srs_error_new(NET_CLOSED, "peer closed, fd:%d, expect:%zu, actual:%zd", _fd, size, n);
    }

    _send_bytes += n;

    return SRS_SUCCESS;
}

srs_error_t SrsSocket::writev(iovec* vec, size_t cnt, ssize_t* nwrite)
{
    if (!vec && cnt > 0) {
        return srs_error_new(NULL_PTR, "iovec is nullptr, cnt:%zu", cnt);
    }

    ssize_t total = 0;
    if (nwrite) {
        *nwrite = 0;
    }

    for (size_t i = 0; i < cnt; ++i) {
        char* data = static_cast<char*>(vec[i].iov_base);
        size_t remaining = vec[i].iov_len;
        if (remaining == 0) {
            continue;
        }

        ssize_t n = St_Coroutine::st_io_send_fully(_fd, data, remaining,
            _send_timeout > 0 ? static_cast<uint64_t>(_send_timeout) : 0);

        if (n > 0) {
            data += n;
            remaining -= static_cast<size_t>(n);
            total += n;
            _send_bytes += n;

            if (nwrite) {
                *nwrite = total;
            }
        }

        if (n < 0) {
            if (is_timeout_error(errno)) {
                return srs_error_new(NET_TIMEOUT, "send timeout, fd:%d, error:%s", _fd, strerror(errno));
            }
            if (is_closed_error(errno)) {
                return srs_error_new(NET_CLOSED, "connection closed, fd:%d, error:%s", _fd, strerror(errno));
            }
            return srs_error_new(NET_WRITE_FAILED, "send failed, fd:%d, error:%s", _fd, strerror(errno));
        }
        if (remaining > 0) {
            return srs_error_new(NET_CLOSED, "peer closed, fd:%d, expect:%zu, actual:%zd",
                                 _fd, vec[i].iov_len, n);
        }
    }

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

bool SrsSocket::is_timeout_error(int error)
{
    return error == ETIMEDOUT || error == ETIME;
}

bool SrsSocket::is_closed_error(int error)
{
    return error == ECONNRESET || error == ECONNABORTED || error == ENOTCONN
        || error == ESHUTDOWN || error == EPIPE;
}