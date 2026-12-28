#include <unordered_map>

#include "srs_core_config.h"
#include "srs_core_util.h"
#include "srs_kernel_resource.h"
#include "srs_server.h"
#include "srs_server_log.h"
#include "rtmp/srs_server_rtmp_conn.h"
#include "http/srs_server_http_flv_conn.h"
#include "http/srs_server_hls_conn.h"

SrsServer::SrsServer()
    : _quit(false)
    , _init(false)
{
}

SrsServer::~SrsServer()
{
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
    } else if (name == "http-flv" || name == "hls") {
        return new SrsHttpListener(name, shared_from_this());
    }

    return nullptr;
}

void SrsServer::init_listeners()
{
    std::vector<std::string> talbes;
    _global_config_manager->get_tables(talbes);
    if (talbes.empty())
        return; 

    for (auto& name : talbes) {
        if (name == "log") {
            continue;
        }

        auto listener = str_to_listener(name);
        if (!listener) {
            LOG_WARN_SERVER("can't find listener, name:%s", name.c_str());
            continue;
        }

        listener->set_endpoint(_global_config_manager->get(name + ".ip", "0,0,0,0"),
                               _global_config_manager->get(name + ".port", -1));

        _listeners.push_back(std::unique_ptr<ISrsIpListener>(listener));
    }
}

srs_error_t SrsServer::init(const std::string& path)
{
    srs_error_t err = SRS_SUCCESS;

    if (_quit) {
        return srs_error_new(STATE_ERROR, "server has quit");
    }

    if (_coro) {
        return srs_error_new(VALID_PTR, "server is already initialized");
    }

    _coro = std::make_unique<SrsCoroutine>("SrsServer");

    err = _global_config_manager->load(path);
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, PARSE_FAILED, "load config failed, path:%s", path.c_str());
    }

    std::string log_path = _global_config_manager->get("log.path", "");
    if (log_path.empty()) {
        err = _global_logger->init();
    } else {
        err = _global_logger->init(log_path);
    }
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, START_FAILED, "initialize logger failed, path:%s", log_path.c_str());
    }

    if ((err = _global_resource_manager->start()) != SRS_SUCCESS) {
        return srs_error_wrap(err, START_FAILED, "start resource manager failed");
    }

    init_listeners();

    _init = true;

    return err;
}

srs_error_t SrsServer::run()
{
    srs_error_t err = SRS_SUCCESS;

    if (_quit) {
        return srs_error_new(STATE_ERROR, "server has quit");
    }

    if (!_init) {
        return srs_error_new(NOT_INIT, "server is not initialized");
    }

    err = listen();
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, STOP, "start listeners failed");
    }

    err = _coro->start(std::bind(&SrsServer::loop, this));
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, STOP, "start server coroutine failed");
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
        return srs_error_new(STATE_ERROR, "server has quit");
    }

    if (!_init) {
        return srs_error_new(NOT_INIT, "server is not initialized");
    }


    for (auto& listener : _listeners) {
        err = listener->listen();
        if (err != SRS_SUCCESS) {
            LOG_ERROR_SERVER("start listener failed, desc:%s", SrsError::desc_all(err).c_str());
            return err;
        }
    }

    return err;
}

void SrsServer::close_listeners()
{
    for (auto& listener : _listeners) {
        listener->close();
    }
}

srs_error_t SrsServer::on_tcp_client(ISrsListener* listener, int fd)
{
    srs_error_t err = SRS_SUCCESS;

    std::shared_ptr<ISrsProtocolReadWriter> io = std::make_shared<SrsSocket>(fd);

    ISrsConn* conn = nullptr;
    
    if (listener->name() == "rtmp") {
        conn = new SrsRtmpConn(io);
    } else if (listener->name() == "http-flv") {
        conn = new SrsHttpFlvConn(io);
    } else if (listener->name() == "hls") {
        conn = new SrsHlsConn(io);
    }

    bool exists = false;
    _global_resource_manager->add(conn, &exists);
    if (exists) {
        return srs_error_new(EXISTS, "connection already exists, listener:%s, fd:%d", listener->name().c_str(), fd);
    }

    if ((err = conn->start()) != SRS_SUCCESS) {
        _global_resource_manager->remove(conn);
        return srs_error_wrap(err, START_FAILED, "start connection failed, listener:%s, fd:%d", listener->name().c_str(), fd);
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
