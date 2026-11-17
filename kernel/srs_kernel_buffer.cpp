#include <string.h>

#include "srs_kernel_buffer.h"

SrsBuffer::SrsBuffer(size_t size)
{
    _data = new char[size];
    _owner = true;
    _capacity = size;
    _read_pos = 0;
    _write_pos = 0;
}

SrsBuffer::SrsBuffer(char* data, size_t size)
{
    _data = data;
    _owner = false;
    _capacity = size;
    _read_pos = 0;
    _write_pos = 0;
}

SrsBuffer::~SrsBuffer()
{
    if (_owner)
        delete[] _data;
}

SrsBuffer::SrsBuffer(const SrsBuffer& other)
{
    _data = nullptr;
    _owner = true;
    _capacity = 0;
    _read_pos = 0;
    _write_pos = 0;
    copy(other);
}

SrsBuffer::SrsBuffer(SrsBuffer&& other)
{
    _data = nullptr;
    _owner = false;
    _capacity = 0;
    _read_pos = 0;
    _write_pos = 0;
    move(std::move(other));
}

SrsBuffer& SrsBuffer::operator=(const SrsBuffer& other)
{
    if (this != &other) {
        copy(other);
    }

    return *this;
}

SrsBuffer& SrsBuffer::operator=(SrsBuffer&& other)
{
    if (this != &other) {
        move(std::move(other));
    }

    return *this;
}

void SrsBuffer::copy(const SrsBuffer& other)
{
    if (!_owner || _capacity < other._capacity) {
        if (_owner) delete[] _data;
        _data = new char[other._capacity];
        _owner = true;
    }

    memcpy(_data, other._data, other._capacity);
    _capacity = other._capacity;
    _read_pos = other._read_pos;
    _write_pos = other._write_pos;
}

void SrsBuffer::move(SrsBuffer&& other)
{
    if (_owner) delete[] _data;

    _data = other._data;
    _owner = other._owner;
    _capacity = other._capacity;
    _read_pos = other._read_pos;
    _write_pos = other._write_pos;

    other._data = nullptr;
    other._owner = false;
    other._capacity = 0;
    other._read_pos = 0;
    other._write_pos = 0;
}

int SrsBuffer::capacity()
{
    return _capacity;
}

const char* SrsBuffer::begin_read() const
{
    if (_read_pos == _write_pos)
        return nullptr;

    return _data + _read_pos;
}

char* SrsBuffer::begin_write()
{
    return _data + _write_pos;
}

void SrsBuffer::retrieve(size_t size)
{
    if (size > _write_pos - _read_pos) {
        retrieve_all();
        return;
    }

    _read_pos += size;
}

void SrsBuffer::retrieve_all()
{   
    _read_pos = _write_pos;
}

void SrsBuffer::written_bytes(size_t size)
{
    if (size > _capacity - _write_pos) {
        _write_pos = _capacity;
        return;
    }

    _write_pos += size;
}

size_t SrsBuffer::readable_bytes() const
{
    return _write_pos - _read_pos;
}

size_t SrsBuffer::writeable_bytes() const
{
    return _capacity - _write_pos;
}

size_t SrsBuffer::capacity() const
{
    return _capacity;
}

void SrsBuffer::clear()
{
    _read_pos = 0;
    _write_pos = 0;
}

void SrsBuffer::resize(size_t size)
{
    if (size <= _capacity) return;

    char* new_data = new char[size];
    memcpy(new_data, _data, _write_pos);
    if (_owner) delete[] _data;
    _data = new_data;
    _owner = true;
    _capacity = size;
}

bool SrsBuffer::require(size_t size) const
{
    if (size > writeable_bytes())
        return false;

    return true;
}

void SrsBuffer::compact()
{
    if (_read_pos == _write_pos) {
        clear();
        return;
    }

    size_t size = readable_bytes();
    memmove(_data, _data + _read_pos, size);
    _read_pos = 0;
    _write_pos = size;
}

bool SrsBuffer::append(const char* data, size_t size)
{
    if (size > writeable_bytes()) 
        return false;

    memcpy(_data + _write_pos, data, size);
    _write_pos += size;

    return true;
}

bool SrsBuffer::append(const std::vector<char>& data)
{
    return append(data.data(), data.size());
}

bool SrsBuffer::write_1bytes(char data)
{
    if (writeable_bytes() < 1) 
        return false;

    _data[_write_pos] = data;
    ++_write_pos;

    return true;
}

bool SrsBuffer::write_4bytes(int32_t data)
{
    if (writeable_bytes() < 4) 
        return false;

    char* p = (char*)&data;
    _data[_write_pos++] = p[3];
    _data[_write_pos++] = p[2];
    _data[_write_pos++] = p[1];
    _data[_write_pos++] = p[0];

    return true;
}

bool SrsBuffer::read_1byte(char& data)
{
    if (readable_bytes() < 1) 
        return false;

    data = _data[_read_pos++];
    return true;
}

SrsMemoryBlock::SrsMemoryBlock(char* data, size_t size)
{
    _data = data;
    _size = size;
}

SrsMemoryBlock::~SrsMemoryBlock()
{
    if (_data) {
        delete[] _data;
        _data = nullptr;
        _size = 0;
    }
}

SrsMemoryBlock::SrsMemoryBlock(const SrsMemoryBlock& other)
{
    _data = nullptr;
    _size = 0;
    copy(other);
}

SrsMemoryBlock::SrsMemoryBlock(SrsMemoryBlock&& other)
{
    _data = nullptr;
    _size = 0;
    move(std::move(other));
}

SrsMemoryBlock& SrsMemoryBlock::operator=(const SrsMemoryBlock& other)
{
    copy(other);
    return *this;
}

SrsMemoryBlock& SrsMemoryBlock::operator=(SrsMemoryBlock&& other)
{
    move(std::move(other));
    return *this;
}

void SrsMemoryBlock::copy(const SrsMemoryBlock& other)
{
    if (this == &other)
        return;

    if (_size < other._size) {
        delete[] _data;
        _data = new char[other._size];
    }

    memcpy(_data, other._data, other._size);
    _size = other._size;
}

void SrsMemoryBlock::move(SrsMemoryBlock&& other)
{
    if (this == &other)
        return;

    delete[] _data;
    _data = other._data;
    _size = other._size;

    other._data = nullptr;
    other._size = 0; 
}

char* SrsMemoryBlock::data()
{
    return _data;
}

const char* SrsMemoryBlock::data() const
{
    return _data;
}

size_t SrsMemoryBlock::size() const
{
    return _size;
}