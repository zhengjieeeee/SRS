#pragma once


#include <memory>
#include <string_view>
#include <map>

#include "3rdparty/llhttp/include/llhttp.h"
#include "srs_kernel_error.h"
#include "srs_protocol_io.h"
#include "srs_protocol_stream.h"

enum class SrsHttpConnType
{   
    Unknown,
    FLV,
    HLS
};  

class SrsHttpRequest
{
public:
    SrsHttpRequest();

    bool is_get() const;

    std::string_view header(const std::string_view& name) const;
    std::string_view query_get(const std::string_view& key) const;

    llhttp_method_t _method;
    
    std::string_view _url;
    std::string_view _path;
    std::string_view _query;
    std::string_view _host;

    int _http_major;
    int _http_minor;

    std::map<std::string_view, std::string_view> _headers;
    std::map<std::string_view, std::string_view> _query_params;

    int64_t _content_length;
    bool _chunked;
    bool _keep_alive;
};

class SrsHttpParser
{
public:
    SrsHttpParser(std::shared_ptr<ISrsProtocolReader> io);

    srs_error_t identify_client(SrsHttpConnType& type, SrsHttpRequest** request);

    srs_error_t recv_request(SrsHttpRequest** req);

private:
    std::shared_ptr<ISrsProtocolReader> _io;

    SrsStream                           _in_buffer;
    llhttp_t                            _http;
    llhttp_settings_t                   _http_settings;
};

class ISrsHttpHandler
{
public:
    ISrsHttpHandler(std::shared_ptr<ISrsProtocolWriter> io);
    virtual ~ISrsHttpHandler() = default;

    virtual srs_error_t on_request(const SrsHttpRequest* request) = 0;

protected:
    std::shared_ptr<ISrsProtocolWriter> _io;
};