#include <stdarg.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "srs_core_log.h"
#include "srs_core_util.h"

std::shared_ptr<SrsLog> _global_logger = std::make_shared<SrsLog>();

const char* LogLevelToString(SrsLogLevel level)
{
    static const char* names[] = {"TRACE", "DEBUG", "INFO", "WARN", "ERROR", "FATAL"};
    int idx = (int)level;
    if (idx < 0 || idx >= (int)(sizeof(names) / sizeof(names[0]))) {
        return "UNKNOWN";
    }
    return names[idx];
}

SrsFileLogWriter::SrsFileLogWriter(const std::string& file_path)
    : _file_path(file_path)
    , _fd(-1)
{
    _fd = ::open(_file_path.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
}

SrsFileLogWriter::~SrsFileLogWriter()
{
    if (_fd >= 0) {
        ::close(_fd);
        _fd = -1;
    }
}

void SrsFileLogWriter::write(const char* msg, size_t size)
{
    if (_fd < 0) {
        return;
    }

    size_t total = 0;
    while (total < size) {
        ssize_t n = ::write(_fd, msg + total, size - total);
        if (n > 0) {
            total += static_cast<size_t>(n);
            continue;
        }
        if (n < 0 && errno == EINTR) {
            continue;
        }

        fprintf(stderr, "\033[31mwrite log file failed, path:%s, error:%s\n\033[0m",
                _file_path.c_str(), strerror(errno));
        break;
    }
}

bool SrsFileLogWriter::is_open() const
{
    return _fd >= 0;
}

void SrsConsoleLogWriter::write(const char* msg, size_t size)
{
    ::write(STDOUT_FILENO, msg, size);
    fflush(stdout);
}

SrsLog::SrsLog()
    : _file(false)
    , _console_logger(std::make_unique<SrsConsoleLogWriter>())
{
}

srs_error_t SrsLog::init()
{
    _file = false;
    if (!_console_logger) {
        _console_logger = std::make_unique<SrsConsoleLogWriter>();
    }

    return SRS_SUCCESS;
}

srs_error_t SrsLog::init(const std::string& path)
{
    if (path.empty()) {
        return srs_error_new(PARSE_FAILED, "log file path is empty");
    }

    std::unique_ptr<SrsFileLogWriter> logger = std::make_unique<SrsFileLogWriter>(path);
    if (!logger->is_open()) {
        return srs_error_new(START_FAILED, "open log file failed, path:%s, error:%s", path.c_str(), strerror(errno));
    }

    _file_logger = std::move(logger);
    _file = true;
    if (!_console_logger) {
        _console_logger = std::make_unique<SrsConsoleLogWriter>();
    }

    return SRS_SUCCESS;
}

void SrsLog::write(SrsLogLevel level, const char* module, const char* file_name, int line, const char* func, const char* fmt, ...)
{
    // format: time [level][module][file:line][func] msg
    thread_local char buf[4096];

    int n = snprintf(buf, sizeof(buf), "%s [%s][%s][%s:%d][%s] ",
                     now_time(), LogLevelToString(level), module, file_name, line, func);
    if (n < 0) {
        return;
    }
    if (n >= (int)sizeof(buf)) {
        n = (int)sizeof(buf) - 1;
    }

    va_list ap;
    va_start(ap, fmt);
    int m = vsnprintf(buf + n, sizeof(buf) - n, fmt, ap);
    va_end(ap);

    size_t total = (size_t)n;
    if (m > 0) {
        total += (size_t)m;
    }
    if (total > sizeof(buf) - 2) {
        total = sizeof(buf) - 2;
    }
    buf[total++] = '\n';

    if (_file) {
        _file_logger->write(buf, total);
    }

    _console_logger->write(buf, total);
}