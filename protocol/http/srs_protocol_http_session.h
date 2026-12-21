#pragma once

#include <memory>
#include <string>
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

    std::string header(const std::string& name) const;
    std::string query_get(const std::string& key) const;

    llhttp_method_t _method;

    std::string _url;
    std::string _path;
    std::string _query;
    std::string _host;

    int _http_major;
    int _http_minor;

    std::map<std::string, std::string> _headers;
    std::map<std::string, std::string> _query_params;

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
    static int on_message_begin(llhttp_t* parser);
    static int on_url(llhttp_t* parser, const char* at, size_t length);
    static int on_header_field(llhttp_t* parser, const char* at, size_t length);
    static int on_header_value(llhttp_t* parser, const char* at, size_t length);
    static int on_header_value_complete(llhttp_t* parser);
    static int on_headers_complete(llhttp_t* parser);
    static int on_message_complete(llhttp_t* parser);

    void commit_header();

private:
    std::shared_ptr<ISrsProtocolReader> _io;

    SrsStream                           _in_buffer;
    llhttp_t                            _http;
    llhttp_settings_t                   _http_settings;
    bool                                _request_complete;
    SrsHttpRequest*                     _cur_req;
    std::string                         _header_field;
    std::string                         _header_value;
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