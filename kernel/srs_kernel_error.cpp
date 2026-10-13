#include <stdarg.h>

#include "srs_kernel_error.h"

void SrsError::build_msg(std::string&msg, const char* fmt, va_list ap)
{
    msg.clear();
    if (!fmt) return;

    va_list ap_copy;
    va_copy(ap_copy, ap);
    int need_len = vsnprintf(nullptr, 0, fmt, ap_copy);
    va_end(ap_copy);

    if (need_len <= 0) return;

    msg.resize(need_len);
    vsnprintf(msg.data(), need_len + 1, fmt, ap);
}

void SrsError::format(SrsError* err, std::string&format)
{
    // format: [coro_id][file][func:line][errno=code][msg] \n
    std::string cur = "[" + std::to_string(err->_coro_id) + "]" + 
                      "[" + std::string(err->_file) + "]" + 
                      "[" + std::string(err->_func) + ":" + std::to_string(err->_line) + "]" +
                      "[" + "errno=" + std::to_string(err->_code) + "]" +
                      "[" + err->_msg + "]" + "\n";
    format.append(cur);
}

SrsError* SrsError::create(int code, int coro_id, const char* file, const char* func, int line, const char* fmt, ...)
{
    SrsError* err = new SrsError();

    err->_code = code;
    err->_coro_id = coro_id;
    err->_wrapped = nullptr;
    err->_file = file;
    err->_func = func;
    err->_line = line;

    va_list ap;
    va_start(ap, fmt);
    build_msg(err->_msg, fmt, ap);
    va_end(ap);

    return err;
}

SrsError* SrsError::wrap(SrsError* err, int code, int coro_id, const char* file, const char* func, int line, const char* fmt, ...)
{
    SrsError* err = new SrsError();

    err->_code = code;
    err->_coro_id = coro_id;
    err->_wrapped = err;
    err->_file = file;
    err->_func = func;
    err->_line = line;

    va_list ap;
    va_start(ap, fmt);
    build_msg(err->_msg, fmt, ap);
    va_end(ap);

    return err;
}

int SrsError::error_code(SrsError* err)
{
    return err->_code;
}

std::string SrsError::desc(SrsError* err)
{
    std::string desc;
    format(err, desc);
    return std::move(desc);
}

std::string SrsError::desc_all(SrsError* err)
{
    std::string desc_all;
    srs_error_t cur_err = err;
    while (cur_err != nullptr) {
        format(cur_err, desc_all);
        cur_err = cur_err->_wrapped;
    }

    return std::move(desc_all);
}