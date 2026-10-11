#include "srs_kernel_buffer.h"

SrsBuffer::SrsBuffer(size_t size)
{

}

SrsBuffer::SrsBuffer(const SrsBuffer& other)
{

}

SrsBuffer::SrsBuffer(SrsBuffer&& other)
{

}

SrsBuffer& SrsBuffer::operator=(const SrsBuffer& other)
{
    copy(other);
}

SrsBuffer& SrsBuffer::operator=(SrsBuffer&& other)
{
    if (this != &other) {
        move(std::move(other));
        return *this;
    }
}

void SrsBuffer::copy(const SrsBuffer& other)
{

}

void SrsBuffer::move(SrsBuffer&& other)
{

}


char* SrsBuffer::begin_read()
{

}

char* SrsBuffer::begin_write()
{

}

void SrsBuffer::retrieve(size_t size)
{

}

void SrsBuffer::retrieve_all()
{

}

void SrsBuffer::written_bytes(size_t size)
{

}

size_t readable_bytes();

size_t writeable_bytes();

size_t capacity();

void clear();

void resize(size_t size);

bool require(size_t size);

void compact();

void swap(std::vector<char>& out);

void append(const char* data, size_t size);

void append(const std::vector<char>& data);