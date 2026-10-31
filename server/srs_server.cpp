#include <unordered_map>

#include "protocol/rtmp/srs_protocol_rtmp_conn.h"

#include "srs_server.h"
#include "srs_server_log.h"

SrsServer::SrsServer()
    : _quit(false)
    , _init(false)
{
}

SrsServer::~SrsServer()
{
    for (auto p : _listeners) {
        if (p) {
            delete p;
            p = nullptr;
        }
    }
}

void SrsServer::loop()
{
    while (true)
    {
        
    }
    
}

ISrsIpListener* SrsServer::str_to_listener(const std::string& name)
{
    if (name == "rtmp") {
        return new SrsTcpListener(name, shared_from_this());
    }

    return nullptr;
}


void SrsServer::init_listeners()
{
    std::vector<std::string> talbes;
    _config_manager->get_tables(talbes);
    if (talbes.empty())
        return; 

    for (auto& name : talbes) {
        auto listener = str_to_listener(name);
        if (!listener) {
            LOG_WARN_SERVER("SrsServer can't find listener, name:%s", name.c_str());
            continue;
        }

        listener->set_endpoint(_config_manager->get(name + ".ip", "0,0,0,0"),
                               _config_manager->get(name + ".port", -1));

        _listeners.push_back(listener);
    }
}

srs_error_t SrsServer::init(const std::string& path)
{
    srs_error_t err = SRS_SUCCESS;

    if (_quit) {
        return srs_error_new(STATE_ERROR, "", "SrsServer is quit");
    }

    if (_coro || _config_manager || _resource_manager) {
        return srs_error_new(VALID_PTR, "", "SrsServer is inited");
    }

    _coro = std::make_unique<SrsCoroutine>("SrsServer");
    _config_manager = std::make_unique<SrsConfigManager>();
    _resource_manager = std::make_unique<SrsResourceManager>();

    err = _config_manager->load(path);
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, PARSE_FAILED, "", "SrsServer resource manager init failed");
    }

    init_listeners();

    _init = true;

    return err;
}

srs_error_t SrsServer::run()
{
    srs_error_t err = SRS_SUCCESS;

    if (_quit) {
        return srs_error_new(STATE_ERROR, "", "SrsServer is quit");
    }

    if (!_init) {
        return srs_error_new(NOT_INIT, "", "SrsServer is not init");
    }

    err = listen();
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, STOP, "", "SrsServer listen failed");
    }

    err = _coro->start(std::bind(&SrsServer::loop, this));
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, STOP, "", "SrsServer run failed");
    }

    return err;
}

void SrsServer::stop(const std::string& reason) 
{
    if (!_quit) {
        _coro->stop(reason);
        _quit = true;
    }
}

void SrsServer::dispose()
{

}

srs_error_t SrsServer::listen()
{
    srs_error_t err = SRS_SUCCESS;
    if (_quit) {
        return srs_error_new(STATE_ERROR, "", "SrsServer is quit");
    }

    if (!_init) {
        return srs_error_new(NOT_INIT, "", "SrsServer is not init");
    }


    for (auto listener : _listeners) {
        err = listener->listen();
        if (err != SRS_SUCCESS) {
            LOG_ERROR_SERVER("SrsServer listener listen failed, desc:%s", SrsError::desc_all(err));
            return err;
        }
    }

    return err;
}

void SrsServer::close_listeners()
{
    for (auto listener : _listeners) {
        listener->close();
    }
}

srs_error_t SrsServer::on_tcp_client(ISrsListener* listener, int fd)
{
    srs_error_t err = SRS_SUCCESS;

    if (listener->name() == "rtmp")
    {
        ISrsProtocolReadWriter* io = new SrsSocket(fd);
        SrsRtmpConn* conn = new SrsRtmpConn(io);
        
        bool exists = false;
        _resource_manager->add(conn, &exists);
        if (exists) {
            return srs_error_new(EXISTS, _coro->get_id(), "SrsRtmpConn is exists, fd:%d", fd);
        }

        err = conn->start();
        if (err != SRS_SUCCESS) {
            return srs_error_wrap(err, START_FAILED, _coro->get_id(), "SrsRtmpConn start failed, fd:%d", fd);
        }
    }

    return err;
}

srs_error_t SrsServer::on_udp_packet(const sockaddr* from, int fromlen, const char* buf, size_t size)
{
    srs_error_t err = SRS_SUCCESS;

    (void)from;
    (void)fromlen;
    (void)buf;
    (void)size;

    return err;
}
