#include "http/srs_protocol_http_session.h"

#include <algorithm>
#include <cctype>

SrsHttpRequest::SrsHttpRequest()
    : _method(HTTP_GET)
    , _http_major(0)
    , _http_minor(0)
    , _content_length(-1)
    , _chunked(false)
    , _keep_alive(false)
{
}

bool SrsHttpRequest::is_get() const
{
    return _method == HTTP_GET;
}

std::string SrsHttpRequest::header(const std::string& name) const
{
    std::string lower_name = name;
    std::transform(lower_name.begin(), lower_name.end(), lower_name.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    auto it = _headers.find(lower_name);
    return it != _headers.end() ? it->second : "";
}

std::string SrsHttpRequest::query_get(const std::string& key) const
{
    auto it = _query_params.find(key);
    return it != _query_params.end() ? it->second : "";
}

SrsHttpParser::SrsHttpParser(std::shared_ptr<ISrsProtocolReader> io)
    : _io(io)
    , _in_buffer(2 * 1024)
    , _request_complete(false)
    , _cur_req(nullptr)
{
    llhttp_settings_init(&_http_settings);
    llhttp_init(&_http, HTTP_REQUEST, &_http_settings);
    _http_settings.on_message_begin    = on_message_begin;
    _http_settings.on_url              = on_url;
    _http_settings.on_header_field     = on_header_field;
    _http_settings.on_header_value     = on_header_value;
    _http_settings.on_header_value_complete = on_header_value_complete;
    _http_settings.on_headers_complete = on_headers_complete;
    _http_settings.on_message_complete = on_message_complete;
}

srs_error_t SrsHttpParser::recv_request(SrsHttpRequest** request)
{
    srs_error_t err = SRS_SUCCESS;

    *request = nullptr;
    llhttp_reset(&_http);
    _http.data = this;

    if (_cur_req) delete _cur_req;

    _cur_req = new SrsHttpRequest();
    ssize_t nread = 0;
    _request_complete = false;
    while (true) {
        if ((err = _in_buffer.recv(_io.get(), &nread)) != SRS_SUCCESS) {
            delete _cur_req;
            _cur_req = nullptr;
            return srs_error_wrap(err, READ_FAILED, "recv request failed");
        }

        const char* data = _in_buffer.begin_read();
        size_t size = _in_buffer.readable_bytes();
        size_t consumed = size;
        llhttp_errno_t code = llhttp_execute(&_http, data, size);
        if (code == HPE_PAUSED) {
            const char* pos = llhttp_get_error_pos(&_http);
            consumed = pos ? static_cast<size_t>(pos - data) : 0;
        } else if (code != HPE_OK) {
            delete _cur_req;
            _cur_req = nullptr;
            return srs_error_new(HTTP_PARSE_FAILED, "parse http request failed: %s", llhttp_errno_name(code));
        }

        _in_buffer.retrieve(consumed);

        if (_request_complete) {
            *request = _cur_req;
            _cur_req = nullptr;
            break;
        }
    }

    return err;
}

int SrsHttpParser::on_message_begin(llhttp_t* parser)
{
    SrsHttpParser* self = static_cast<SrsHttpParser*>(parser->data);
    self->_request_complete = false;
    self->_header_field.clear();
    self->_header_value.clear();
    return 0;
}

int SrsHttpParser::on_url(llhttp_t* parser, const char* at, size_t length)
{
    SrsHttpParser* self = static_cast<SrsHttpParser*>(parser->data);
    if (!self->_cur_req) {
        return 1;
    }

    self->_cur_req->_url.append(at, length);
    return 0;
}

int SrsHttpParser::on_header_field(llhttp_t* parser, const char* at, size_t length)
{
    SrsHttpParser* self = static_cast<SrsHttpParser*>(parser->data);
    self->_header_field.append(at, length);
    return 0;
}

int SrsHttpParser::on_header_value(llhttp_t* parser, const char* at, size_t length)
{
    SrsHttpParser* self = static_cast<SrsHttpParser*>(parser->data);
    self->_header_value.append(at, length);
    return 0;
}

int SrsHttpParser::on_header_value_complete(llhttp_t* parser)
{
    SrsHttpParser* self = static_cast<SrsHttpParser*>(parser->data);
    self->commit_header();
    return 0;
}

int SrsHttpParser::on_headers_complete(llhttp_t* parser)
{
    SrsHttpParser* self = static_cast<SrsHttpParser*>(parser->data);
    if (!self->_cur_req) {
        return 1;
    }

    self->commit_header();

    SrsHttpRequest* req = self->_cur_req;
    req->_method = static_cast<llhttp_method_t>(parser->method);
    req->_http_major = parser->http_major;
    req->_http_minor = parser->http_minor;
    req->_content_length = (parser->flags & F_CONTENT_LENGTH)
        ? static_cast<int64_t>(parser->content_length) : -1;
    req->_chunked = (parser->flags & F_CHUNKED) != 0;
    req->_keep_alive = llhttp_should_keep_alive(parser) != 0;

    auto host = req->_headers.find("host");
    if (host != req->_headers.end()) {
        req->_host = host->second;
    }

    size_t query_pos = req->_url.find('?');
    req->_path = req->_url.substr(0, query_pos);
    if (query_pos != std::string::npos) {
        req->_query = req->_url.substr(query_pos + 1);
    }

    size_t start = 0;
    while (start < req->_query.size()) {
        size_t end = req->_query.find('&', start);
        std::string item = req->_query.substr(start, end - start);
        size_t equal = item.find('=');
        if (equal != std::string::npos && equal > 0) {
            req->_query_params[item.substr(0, equal)] = item.substr(equal + 1);
        }

        if (end == std::string::npos) {
            break;
        }
        start = end + 1;
    }

    self->_request_complete = true;
    llhttp_pause(parser);
    return 0;
}

int SrsHttpParser::on_message_complete(llhttp_t* parser)
{
    SrsHttpParser* self = static_cast<SrsHttpParser*>(parser->data);
    self->_request_complete = true;
    return 0;
}

void SrsHttpParser::commit_header()
{
    if (_header_field.empty()) {
        _header_value.clear();
        return;
    }

    std::transform(_header_field.begin(), _header_field.end(), _header_field.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (_cur_req) {
        _cur_req->_headers[_header_field] = _header_value;
    }

    _header_field.clear();
    _header_value.clear();
}
