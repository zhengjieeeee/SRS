#include "srs_protocol_stream.h"

SrsStream::SrsStream(size_t size)
{
    _buffer = std::make_unique<SrsBuffer>(size);
}

srs_error_t SrsStream::recv(ISrsProtocolReader* io, size_t size)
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
        return srs_error_wrap(err, READ_FULLY_FAILED, "read fully failed");
    }

    if (n != size) {
        return srs_error_new(READ_FULLY_FAILED, "incomplete read, actual:%d, expected:%d", (int)n, size);
    }

    _buffer->written_bytes(n);

    return err;
}

size_t SrsStream::readable_bytes() const
{
    return _buffer->readable_bytes();
}

const char* SrsStream::begin_read() const
{
    return _buffer->begin_read();
}

void SrsStream::retrieve(size_t size)
{
    _buffer->retrieve(size);
}

bool SrsStream::read_1byte(char& data)
{
    return _buffer->read_1byte(data);
}

char* SrsStream::read_slice(size_t size)
{
    if (_buffer->readable_bytes() < (size_t)size) {
        return nullptr;
    }

    char* data = const_cast<char*>(_buffer->begin_read());
    _buffer->retrieve(size);

    return data;
}

size_t SrsStream::capacity()
{
    return _buffer->capacity();
}