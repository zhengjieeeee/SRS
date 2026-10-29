#pragma once

#include <string>

#include "srs_protocol_io.h"

class SrsSocket : public ISrsProtocolReadWriter
{
public:
    SrsSocket(int fd, const std::string& coro_id);
    ~SrsSocket();

    // ISrsReader
    srs_error_t read(void* buf, size_t size, ssize_t* nread) override;

    // ISrsWriter
    srs_error_t write(void* buf, size_t size, ssize_t* nwrite) override;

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
    int _fd;
    std::string _coro_id;
    int64_t _recv_timeout;
    int64_t _send_timeout;
    int64_t _recv_bytes;
    int64_t _send_bytes;
};