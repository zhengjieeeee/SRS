#pragma once

#include <memory>
#include <vector>

#include "srs_core_config.h"
#include "srs_kernel_resource.h"
#include "srs_server_listener.h"

class SrsServer : public ISrsTcpHandler, public ISrsUdpHandler, public ISrsCoroutineHandler, public std::enable_shared_from_this<SrsServer>
{
public:
    SrsServer();
    ~SrsServer();

    srs_error_t init(const std::string& path);

    srs_error_t run();

    void stop(const std::string& reason) override;

private:
    void loop() override;
    
    void dispose();

    srs_error_t listen();

    void close_listeners();

    srs_error_t on_tcp_client(ISrsListener* listener, int fd) override;

    srs_error_t on_udp_packet(const sockaddr* from, int fromlen, const char* buf, size_t size) override;

private:
    void init_listeners();

    ISrsIpListener* str_to_listener(const std::string& name);

private:
    std::unique_ptr<SrsCoroutine>           _coro;
    std::unique_ptr<SrsConfigManager>       _config_manager;
    std::unique_ptr<SrsResourceManager>     _resource_manager;
    std::vector<ISrsIpListener*>            _listeners;
    bool                                    _quit;
    bool                                    _init;
};