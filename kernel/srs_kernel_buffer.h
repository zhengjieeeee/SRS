#pragma once

#include <vector>
#include <stdint.h>

class SrsBuffer
{
public:
    SrsBuffer(size_t size);
    SrsBuffer(char* data, size_t size);

    ~SrsBuffer();

    SrsBuffer(const SrsBuffer& other);
    SrsBuffer(SrsBuffer&& other);
    SrsBuffer& operator=(const SrsBuffer& other);
    SrsBuffer& operator=(SrsBuffer&& other);

    int capacity();

    const char* begin_read() const;

    char* begin_write();

    void retrieve(size_t size);

    void retrieve_all();

    void written_bytes(size_t size);

    size_t readable_bytes() const;

    size_t writeable_bytes() const;

    size_t capacity() const;

    void clear();

    void resize(size_t size);

    bool require(size_t size) const;
    
    void compact();

    bool append(const char* data, size_t size);

    bool append(const std::vector<char>& data);

    bool write_1bytes(char data);

    bool write_4bytes(int32_t dta);

    bool read_1byte(char& data);

private:
    void copy(const SrsBuffer& other);

    void move(SrsBuffer&& other);

private:
    char* _data;
    bool _owner;
    size_t _capacity;
    size_t _read_pos;
    size_t _write_pos;   
};

class SrsMemoryBlock
{
public:
    SrsMemoryBlock(char* data, size_t size);
    ~SrsMemoryBlock();

    SrsMemoryBlock(const SrsMemoryBlock& other);
    SrsMemoryBlock(SrsMemoryBlock&& other);
    SrsMemoryBlock& operator=(const SrsMemoryBlock& other);
    SrsMemoryBlock& operator=(SrsMemoryBlock&& other);

    char* data();
    const char* data() const;

    size_t size() const;

private:
    void copy(const SrsMemoryBlock& other);

    void move(SrsMemoryBlock&& other);

private:
    char* _data;
    size_t _size;
};