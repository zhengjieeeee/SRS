#include <stdarg.h>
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

void SrsFileLogWriter::write(const char* msg, size_t size)
{

}

void SrsConsoleLogWriter::write(const char* msg, size_t size)
{
    ::write(STDOUT_FILENO, msg, size);
    fflush(stdout);
}

SrsLog::SrsLog()
{
    _file = false;
    _console_logger = std::make_unique<SrsConsoleLogWriter>();
}

SrsLog::~SrsLog()
{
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