#pragma once

#include <memory>
#include <sys/socket.h>

#include "3rdparty/llhttp/include/llhttp.h"

#include "kernel/srs_kernel_error.h"
#include "kernel/srs_kernel_st.h"
#include "kernel/srs_kernel_buffer.h"

class ISrsListener
{
public:
    ISrsListener() = default;
    virtual ~ISrsListener() = default;

    virtual srs_error_t listen() = 0;
    virtual std::string name() = 0;
};

class ISrsIpListener : public ISrsListener
{
public:
    ISrsIpListener() = default;
    virtual ~ISrsIpListener() = default;

    virtual void set_endpoint(const std::string& ip, uint16_t port) = 0;
    virtual void close() = 0;
};

class ISrsTcpHandler
{
public:
    virtual srs_error_t on_tcp_client(ISrsListener* listener, int fd) = 0;
};

class ISrsUdpHandler
{
public:
    virtual srs_error_t on_udp_packet(const sockaddr* from, int fromlen, const char* buf, size_t size) = 0;
};

class SrsTcpListener : public ISrsIpListener, public ISrsCoroutineHandler
{
public:
    SrsTcpListener(const std::string& name, std::shared_ptr<ISrsTcpHandler> handler);

    // ISrsIpListener
    srs_error_t listen() override;

    void set_endpoint(const std::string& ip, uint16_t port) override;

    void close() override;

    std::string name();

    // ISrsCoroutineHandler
    void loop() override;

    void stop(const std::string& reason) override;

protected:
    int _listen_fd;
    std::string _ip;
    uint16_t _port; 
    std::string _name;

    std::shared_ptr<ISrsTcpHandler> _handler;
    std::unique_ptr<SrsCoroutine> _coro;
};

class SrsUdpListener : public ISrsIpListener, public ISrsCoroutineHandler
{
public:
    SrsUdpListener(const std::string& name, std::shared_ptr<ISrsUdpHandler> handler);

    // ISrsIpListener
    srs_error_t listen() override;

    void set_endpoint(const std::string& ip, uint16_t port) override;

    void close() override;

    std::string name();

    // ISrsCoroutineHandler
    void loop() override;

    void stop(const std::string& reason) override;

private:
    int _listen_fd;
    std::string _ip;
    uint16_t _port;
    std::string _name;

    std::shared_ptr<ISrsUdpHandler> _handler;
    std::unique_ptr<SrsCoroutine> _coro;
    SrsBuffer _buf;
};

class SrsHttpListener : public SrsTcpListener
{
public:
    SrsHttpListener(const std::string& name, std::shared_ptr<ISrsTcpHandler> handler);
};