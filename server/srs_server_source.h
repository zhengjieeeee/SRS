#pragma once

#include <memory>
#include <map>
#include <string>
#include <type_traits>

#include "srs_core_memory.h"
#include "srs_kernel_error.h"

class ISrsSource
{
public:
    virtual ~ISrsSource() = default;
    virtual bool expired() = 0;
};

#include "rtmp/srs_server_rtmp_source.h"

class SrsSourceManager
{
public:
    SrsSourceManager() = default;
    ~SrsSourceManager() = default;

    srs_error_t init();
    void dispose();

    // Periodically recycle sources that have no consumers, triggered every second by SrsServer's cycle.
    void gc();

    template<typename T>
    srs_error_t fetch_or_create(const std::string& key, SrsSharedPtr<T>& source);

    template<typename T>
    SrsSharedPtr<T> fetch(const std::string& key);

private:
    template<typename T>
    srs_error_t fetch_or_create(const std::string& key, SrsSharedPtr<T>& source, std::map<std::string, SrsSharedPtr<T>>& pool);

    template<typename T>
    SrsSharedPtr<T> fetch(const std::string& key, std::map<std::string, SrsSharedPtr<T>>& pool);
    
private:
    std::map<std::string, SrsSharedPtr<SrsLiveSource>> _rtmp_source;
};

#include "srs_server_source.inl"

extern std::shared_ptr<SrsSourceManager> _global_source_manager;