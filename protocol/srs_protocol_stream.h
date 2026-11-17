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

    srs_error_t recv(ISrsProtocolReader* io, int size);

    bool  read_1byte(char& data);
    char* read_slice(int size);

private:
    std::unique_ptr<SrsBuffer> _buffer;
};
