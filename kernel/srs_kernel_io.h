#pragma once

#include <sys/uio.h>

#include "kernel/srs_kernel_error.h"

class ISrsSeeker
{
public:
    ISrsSeeker() = default;
    virtual ~ISrsSeeker() = default;

    virtual srs_error_t lseek(off_t offset, int whence, off_t* seeked) = 0;
};

class ISrsReader
{
public:
    virtual srs_error_t read(void* buf, size_t size, ssize_t* nread) = 0;
};

class ISrsReadSeeker : public ISrsReader, public ISrsSeeker {};

class ISrsWriter
{
public:
    virtual srs_error_t write(void* buf, size_t size, ssize_t* nwrite) = 0;

    virtual srs_error_t write_fully(void* buf, size_t size, ssize_t* nwrite) = 0;

    virtual srs_error_t writev(iovec* vec, size_t cnt, ssize_t* nwrite) = 0;
};

class ISrsWriteSeeker : public ISrsWriter, public ISrsSeeker {};

class ISrsIOStatistics
{
public:
    virtual int64_t get_recv_bytes() = 0;
    virtual int64_t get_send_bytes() = 0;
};