#pragma once

#include <vector>

class SrsBuffer
{
public:
    SrsBuffer(size_t size);
    ~SrsBuffer() = default;

    SrsBuffer(const SrsBuffer& other);
    SrsBuffer(SrsBuffer&& other);
    SrsBuffer& operator=(const SrsBuffer& other);
    SrsBuffer& operator=(SrsBuffer&& other);

    char* begin_read();

    char* begin_write();

    void retrieve(size_t size);
    
    void retrieve_all();

    void written_bytes(size_t size);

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

private:
    void copy(const SrsBuffer& other);

    void move(SrsBuffer&& other);

private:
    char* _data;
    size_t _read_pos;
    size_t _write_pos;   
};