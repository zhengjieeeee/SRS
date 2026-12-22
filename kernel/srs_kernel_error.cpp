#include <stdarg.h>

#include "srs_kernel_error.h"
#include "srs_kernel_st.h"

void SrsError::build_msg(std::string&msg, const char* fmt, va_list ap)
{
    msg.clear();
    if (!fmt) return;

    va_list ap_copy;
    va_copy(ap_copy, ap);
    int need_len = vsnprintf(nullptr, 0, fmt, ap_copy);
    va_end(ap_copy);

    if (need_len <= 0) return;

    msg.resize(static_cast<size_t>(need_len));
    vsnprintf(msg.data(), static_cast<size_t>(need_len + 1), fmt, ap);
}

void SrsError::format(SrsError* err, std::string&format)
{
    // format: [coro_id][file:line][func][errno=code][msg] \n
    std::string cur = "[" + err->_coro_id + "]" + 
                      "[" + std::string(err->_file) + ":" + std::to_string(err->_line) + "]" + 
                      "[" + std::string(err->_func) + "]" +
                      "[" + "err=" + std::to_string(err->_code) + "]" +
                      err->_msg + "\n";
    format.append(cur);
}

SrsError* SrsError::create(int code, const char* file, const char* func, int line, const char* fmt, ...)
{
    SrsError* err = new SrsError();

    err->_code = code;
    err->_coro_id = srs_get_current_coro_id();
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

SrsError* SrsError::wrap(SrsError* err, int code, const char* file, const char* func, int line, const char* fmt, ...)
{
    SrsError* wrapper = new SrsError();

    wrapper->_code = code;
    wrapper->_coro_id = srs_get_current_coro_id();
    wrapper->_wrapped = err;
    wrapper->_file = file;
    wrapper->_func = func;
    wrapper->_line = line;

    va_list ap;
    va_start(ap, fmt);
    build_msg(wrapper->_msg, fmt, ap);
    va_end(ap);

    return wrapper;
}

int SrsError::error_code(SrsError* err)
{
    return err ? err->_code : 0;
}

int SrsError::root_error_code(SrsError* err)
{
    if (!err) {
        return 0;
    }

    while (err->_wrapped) {
        err = err->_wrapped;
    }

    return err->_code;
}

std::string SrsError::desc(SrsError* err)
{
    if (!err) {
        return "NULL";
    }

    std::string desc;
    format(err, desc);
    return desc;
}

std::string SrsError::desc_all(SrsError* err)
{
    if (!err) {
        return "NULL";
    }

    std::string desc_all = "\n";
    srs_error_t cur_err = err;
    while (cur_err != nullptr) {
        format(cur_err, desc_all);
        cur_err = cur_err->_wrapped;
    }

    return desc_all;
}

SrsError* SrsError::copy(SrsError* err)
{
    if (err == SRS_SUCCESS) 
        return SRS_SUCCESS;

    SrsError* root = new SrsError();
    *root = *err;
    root->_wrapped = copy(err->_wrapped);

    return root;
}