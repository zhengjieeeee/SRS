#pragma once

#include <string>

#include "srs_kernel_io.h"

class ISrsFileWriter : public ISrsWriteSeeker
{
public:
    virtual ~ISrsFileWriter() = default;

    virtual srs_error_t open(const std::string& path) = 0;
    virtual void close() = 0;
    virtual bool is_open() = 0;

    virtual int64_t tellg() = 0;
    virtual int64_t file_size() = 0;
};

class SrsFileWriter : public ISrsFileWriter
{
public:
    SrsFileWriter();
    ~SrsFileWriter();

    srs_error_t open(const std::string& path) override;
    void close() override;
    bool is_open() override;

    int64_t tellg() override;
    int64_t file_size() override;

    srs_error_t write(void* buf, size_t size, ssize_t* nwrite) override;

    srs_error_t write_fully(void* buf, size_t size, ssize_t* nwrite) override;

    srs_error_t writev(iovec* vec, size_t cnt, ssize_t* nwrite) override;

    srs_error_t lseek(off_t offset, int whence, off_t* seeked) override;

private:
    std::string _file_path;
    int _fd;
    bool _is_open;
};