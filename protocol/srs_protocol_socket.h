#pragma once

#include <string>

#include "srs_protocol_io.h"

class SrsSocket : public ISrsProtocolReadWriter
{
public:
    SrsSocket(int fd);
    ~SrsSocket();

    // ISrsReader
    srs_error_t read(void* buf, size_t size, ssize_t* nread) override;

    // ISrsWriter
    srs_error_t write(void* buf, size_t size, ssize_t* nwrite) override;
    srs_error_t write_fully(void* buf, size_t size, ssize_t* nwrite) override;
    srs_error_t writev(iovec* vec, size_t cnt, ssize_t* nwrite) override;

    // ISrsProtocolReader
    void set_recv_timeout(int64_t  tm) override;
    int64_t  get_recv_timeout() override;

    srs_error_t read_fully(void* buf, size_t size, ssize_t* nread) override;

    // ISrsProtocolWriter
    void set_send_timeout(int64_t  tm) override;
    int64_t  get_send_timeout() override;

    // ISrsIOStatistics
    int64_t get_recv_bytes() override;
    int64_t get_send_bytes() override;

private:
    static bool is_timeout_error(int error);
    static bool is_closed_error(int error);

private:
    int _fd;
    int64_t _recv_timeout;
    int64_t _send_timeout;
    int64_t _recv_bytes;
    int64_t _send_bytes;
};