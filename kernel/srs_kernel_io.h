#pragma once

#include "kernel/srs_kernel_error.h"

class ISrsSeeker
{
public:
    ISrsSeeker();
    virtual ~ISrsSeeker();

    virtual srs_error_t lseek();
};

class ISrsReader
{

};

class ISrsReadSeeker : public ISrsReader, public ISrsSeeker
{

};

class ISrsWriter
{

};

class ISrsWriteSeeker : public ISrsWriter, public ISrsSeeker
{

};

class ISrsIOStatistics
{

};