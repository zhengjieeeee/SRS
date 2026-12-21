#pragma once

#include <memory>

#include "srs_kernel_buffer.h"
#include "srs_kernel_error.h"
#include "srs_protocol_io.h"

class SrsStream
{
public:
    SrsStream(size_t size);
    ~SrsStream() = default;

    srs_error_t recv_fully(ISrsProtocolReader* io, size_t size);
    srs_error_t recv(ISrsProtocolReader* io, ssize_t* nread);

    size_t readable_bytes() const;
    const char* begin_read() const;
    void retrieve(size_t size);

    bool  read_1byte(char& data);
    char* read_slice(size_t size);

    size_t capacity();
    
private:
    std::unique_ptr<SrsBuffer> _buffer;
};
