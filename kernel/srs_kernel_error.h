#pragma once

#include <string>

enum SrsErrorCode
{
    // common
    NULL_PTR = 0,
    VALID_PTR,
    STOP,
    EMPTY,
    FULL,
    NOT_INIT,
    INIT_FAILED,
    PARSE_FAILED,
    STATE_ERROR,
    EXISTS,
    START_FAILED,
    NOT_FOUND,
    ENQUEUE_FAILED,
    OPEN_FAILED,
    LSEEK_FAILED,

    // Coroutine
    COROUTINE_START_FAILED = 100,

    // net
    NET_INIT_FAILED = 200,
    NET_READ_FAILED,
    NET_WRITE_FAILED,
    NET_TIMEOUT,
    NET_CLOSED,

    HTTP_READ_FAILED,
    HTTP_PARSE_FAILED,
    HTTP_VAILD_REQUEST,

    // io
    READ_FAILED,
    READ_FULLY_FAILED,
    WRITE_FAILED,

    // rtmp
    RTMP_VERSION_ERROR,
    RTMP_HANDSHAKE_ERROR,
    RTMP_ENCODE_ERROR,
    RTMP_DECODE_ERROR,

    // flv
    FLV_HEADER_FAILED,
    FLV_ENCODE_ERROR,
    FLV_DECODE_ERROR,
};

class SrsError
{
public:
    static SrsError* create(int code, const char* file, const char* func, int line, const char* fmt, ...);
    static SrsError* wrap(SrsError* err, int code, const char* file, const char* func, int line, const char* fmt, ...);
    static int error_code(SrsError* err);
    static int root_error_code(SrsError* err);
    static std::string desc(SrsError* err);
    static std::string desc_all(SrsError* err);
    static SrsError* copy(SrsError* err);
    
    int _code = -1;
    std::string _coro_id = "NULL";
    SrsError* _wrapped = nullptr;
    std::string _msg = "";
    const char* _file = nullptr;
    const char*_func = nullptr;
    int _line = -1;

private:
    static void build_msg(std::string&msg, const char* fmt, va_list ap);
    static void format(SrsError* err, std::string&format);
};

using srs_error_t = SrsError*;

#define SRS_SUCCESS nullptr
#define srs_error_new(code, fmt, ...) SrsError::create(code, __FILE__, __FUNCTION__, __LINE__, fmt, ##__VA_ARGS__)
#define srs_error_wrap(err, code, fmt, ...) SrsError::wrap(err, code, __FILE__, __FUNCTION__, __LINE__, fmt, ##__VA_ARGS__)
#define srs_error_free(err)                         \
do {                                                \
    srs_error_t cur_err = (err);                    \
    while (cur_err != nullptr) {                    \
        srs_error_t next_err = cur_err->_wrapped;   \
        delete cur_err;                             \
        cur_err = next_err;                         \
    }                                               \
    (err) = nullptr;                                \
} while (0)
