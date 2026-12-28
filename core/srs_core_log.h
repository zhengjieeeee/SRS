#pragma once

#include <string>
#include <memory>

#include "srs_core_memory.h"
#include "srs_kernel_error.h"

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
    SrsFileLogWriter(const std::string& file_path);
    ~SrsFileLogWriter();

    void write(const char* msg, size_t size) override;
    bool is_open() const;

protected:
    std::string _file_path;
    int _fd;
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
    ~SrsLog() = default;

    srs_error_t init();
    srs_error_t init(const std::string& path);

    void write(SrsLogLevel level, const char* module, const char* file_name, int line, const char* func, const char* fmt, ...);

private:
    bool                                    _file;
    std::unique_ptr<SrsFileLogWriter>       _file_logger;
    std::unique_ptr<SrsConsoleLogWriter>    _console_logger;
};

extern std::shared_ptr<SrsLog> _global_logger;

#define LOG_TRACE(module, fmt, ...) _global_logger->write(SrsLogLevel::TRACE, module, __FILE__, __LINE__, __FUNCTION__, fmt, ##__VA_ARGS__)
#define LOG_DEBUG(module, fmt, ...) _global_logger->write(SrsLogLevel::DEBUG, module, __FILE__, __LINE__, __FUNCTION__, fmt, ##__VA_ARGS__)
#define LOG_INFO(module, fmt, ...)  _global_logger->write(SrsLogLevel::INFO, module, __FILE__, __LINE__, __FUNCTION__, fmt, ##__VA_ARGS__)
#define LOG_WARN(module, fmt, ...)  _global_logger->write(SrsLogLevel::WARN, module, __FILE__, __LINE__, __FUNCTION__, fmt, ##__VA_ARGS__)
#define LOG_ERROR(module, fmt, ...) _global_logger->write(SrsLogLevel::ERROR, module, __FILE__, __LINE__, __FUNCTION__, fmt, ##__VA_ARGS__)
#define LOG_FATAL(module, fmt, ...) _global_logger->write(SrsLogLevel::FATAL, module, __FILE__, __LINE__, __FUNCTION__, fmt, ##__VA_ARGS__)