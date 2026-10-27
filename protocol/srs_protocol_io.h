#pragma once

#include "kernel/srs_kernel_io.h"

class ISrsProtocolReader : public ISrsReader, virtual public ISrsIOStatistics
{
public:
    virtual void set_recv_timeout(int64_t  tm) = 0;
    virtual int64_t  get_recv_timeout() = 0;

    virtual srs_error_t read_fully(void* buf, size_t size, ssize_t* nread) = 0;
};

class ISrsProtocolWriter : public ISrsWriter, virtual public ISrsIOStatistics
{
public:
    virtual void set_send_timeout(int64_t  tm) = 0;
    virtual int64_t  get_send_timeout() = 0;
};

class ISrsProtocolReadWriter : public ISrsProtocolReader, public ISrsProtocolWriter {};
