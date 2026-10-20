#pragma once

#include <string>

class ISrsConnection
{
public:
    ISrsConnection() = default;
    virtual ~ISrsConnection();

    virtual std::string remote_ip() = 0;
};