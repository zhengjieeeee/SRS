#pragma once

#include <string>

#include "srs_core_memory.h"

enum class SrsLogLevel
{
    TRACE,
    DEBUG,
    INFO,
    WARN,
    ERROR,
    FATAL
};

class SrsLogWriter
{
    SrsLogWriter();
    virtual ~SrsLogWriter();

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

    void write(SrsLogLevel level, const char* module, const char* file_name, const char* fmt, ...);

private:
    bool                    _file;
    SrsFileLogWriter*       _file_logger;
    SrsConsoleLogWriter*    _console_logger;
};

extern SrsUniquePtr<SrsLog> _global_logger;

#define LOG_TRACE(module, fmt, ...) _global_logger->write(SrsLogLevel::TRACE, module, __FILE_NAME__, fmt, ##__VA_ARGS__)
#define LOG_DEBUG(module, fmt, ...) _global_logger->write(SrsLogLevel::DEBUG, module, __FILE_NAME__, fmt, ##__VA_ARGS__)
#define LOG_INFO(module, fmt, ...)  _global_logger->write(SrsLogLevel::INFO, module, __FILE_NAME__, fmt, ##__VA_ARGS__)
#define LOG_WARN(module, fmt, ...)  _global_logger->write(SrsLogLevel::WARN, module, __FILE_NAME__, fmt, ##__VA_ARGS__)
#define LOG_ERROR(module, fmt, ...) _global_logger->write(SrsLogLevel::ERROR, module, __FILE_NAME__, fmt, ##__VA_ARGS__)
#define LOG_FATAL(module, fmt, ...) _global_logger->write(SrsLogLevel::FATAL, module, __FILE_NAME__, fmt, ##__VA_ARGS__)