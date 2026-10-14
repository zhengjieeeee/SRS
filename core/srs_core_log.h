#pragma once

#include <string>
#include <memory>
#include <cstring>

#include "srs_core_memory.h"

// __FILE_NAME__ is only available since GCC 12, extract basename at runtime instead.
inline const char* srs_log_basename(const char* path)
{
    const char* s = strrchr(path, '/');
    const char* b = strrchr(path, '\\');
    const char* p = (s && b) ? (s > b ? s : b) : (s ? s : b);
    return p ? p + 1 : path;
}

enum class SrsLogLevel
{
    TRACE,
    DEBUG,
    INFO,
    WARN,
    ERROR,
    FATAL
};

const char* LogLevelToString(SrsLogLevel level);

class SrsLogWriter
{
public:
    SrsLogWriter() = default;
    virtual ~SrsLogWriter() = default;

    virtual void write(const char* msg, size_t size) = 0;
    void write(const std::string& msg)
    {
        write(msg.c_str(), msg.size());
    }
};

class SrsFileLogWriter : public SrsLogWriter
{
public:
    SrsFileLogWriter(const char* file_path);
    ~SrsFileLogWriter();

    void write(const char* msg, size_t size) override;
};  

class SrsConsoleLogWriter : public SrsLogWriter
{
public:
    SrsConsoleLogWriter() = default;
    ~SrsConsoleLogWriter() = default;

    void write(const char* msg, size_t size) override;
};

class SrsLog
{
public:
    SrsLog();
    ~SrsLog();

    void write(SrsLogLevel level, const char* module, const char* file_name, int line, const char* fmt, ...);

private:
    bool                                    _file;
    std::unique_ptr<SrsFileLogWriter>       _file_logger;
    std::unique_ptr<SrsConsoleLogWriter>    _console_logger;
};

extern SrsUniquePtr<SrsLog> _global_logger;

#define LOG_TRACE(module, fmt, ...) _global_logger->write(SrsLogLevel::TRACE, module, srs_log_basename(__FILE__), __LINE__, fmt, ##__VA_ARGS__)
#define LOG_DEBUG(module, fmt, ...) _global_logger->write(SrsLogLevel::DEBUG, module, srs_log_basename(__FILE__), __LINE__,fmt, ##__VA_ARGS__)
#define LOG_INFO(module, fmt, ...)  _global_logger->write(SrsLogLevel::INFO, module, srs_log_basename(__FILE__), __LINE__,fmt, ##__VA_ARGS__)
#define LOG_WARN(module, fmt, ...)  _global_logger->write(SrsLogLevel::WARN, module, srs_log_basename(__FILE__), __LINE__,fmt, ##__VA_ARGS__)
#define LOG_ERROR(module, fmt, ...) _global_logger->write(SrsLogLevel::ERROR, module, srs_log_basename(__FILE__), __LINE__,fmt, ##__VA_ARGS__)
#define LOG_FATAL(module, fmt, ...) _global_logger->write(SrsLogLevel::FATAL, module, srs_log_basename(__FILE__), __LINE__,fmt, ##__VA_ARGS__)