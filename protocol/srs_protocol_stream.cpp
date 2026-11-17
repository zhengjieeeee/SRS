#include "srs_protocol_stream.h"

SrsStream::SrsStream(size_t size)
{
    _buffer = std::make_unique<SrsBuffer>(size);
}

srs_error_t SrsStream::recv(ISrsProtocolReader* io, int size)
{
    srs_error_t err = SRS_SUCCESS;

    if (_buffer->readable_bytes() >= (size_t)size) {
        return err;
    }

    _buffer->compact();

    while (_buffer->writeable_bytes() < (size_t)size) {
        _buffer->resize(2 * _buffer->capacity());
    }

    ssize_t n = 0;
    if ((err = io->read_fully(_buffer->begin_write(), size, &n)) != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FULLY_FAILED, "SrsStream read fully failed");
    }

    if (n != size) {
        return srs_error_new(READ_FULLY_FAILED, "SrsStream read bytes:%d, need bytes:%d", (int)n, size);
    }

    _buffer->written_bytes(n);

    return err;
}

bool SrsStream::read_1byte(char& data)
{
    return _buffer->read_1byte(data);
}

char* SrsStream::read_slice(int size)
{
    if (_buffer->readable_bytes() < (size_t)size) {
        return nullptr;
    }

    char* data = const_cast<char*>(_buffer->begin_read());
    _buffer->retrieve(size);

    return data;
}
