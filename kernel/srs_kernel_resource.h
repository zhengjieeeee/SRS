#pragma once

#include <string>

#include "srs_kernel_error.h"

class ISrsResource
{
public:
    ISrsResource() = default;
    virtual ~ISrsResource();

    virtual const std::string& get_id() = 0;

    virtual const std::string& desc() = 0;
};

class ISrsDisposingHandler
{
public:
    ISrsDisposingHandler() = default;
    virtual ~ISrsDisposingHandler();

    virtual void on_before_dispose(ISrsResource* resource);

    virtual void on_disposing(ISrsResource* resource);
};

class ISrsResourceManager
{
public:
    ISrsResourceManager() = default;
    virtual ~ISrsResourceManager();

    virtual srs_error_t start();

    virtual bool empty() = 0;

    virtual size_t size() = 0;

    virtual void add(ISrsResource* conn, bool* exists = nullptr) = 0;

    virtual void add_with_id(const std::string& id, ISrsResource* conn) = 0;

    virtual void add_with_name(const std::string& name, ISrsResource* conn) = 0;

    virtual ISrsResource* at(int index) = 0;

    virtual ISrsResource* find_by_id(const std::string& id) = 0;

    virtual ISrsResource* find_by_name(const std::string& name) = 0;

    virtual void remove(ISrsResource* conn) = 0;

    virtual void subscribe(ISrsDisposingHandler* handler) = 0;

    virtual void unsubscribe(ISrsDisposingHandler* handler) = 0;
};

class SrsResourceManager : public ISrsResourceManager
{
public:
    SrsResourceManager() = default;
    ~SrsResourceManager() = default;

    srs_error_t start() override;

    bool empty() override;

    size_t size() override;

    void add(ISrsResource* conn, bool* exists = nullptr) override;
    
    void add_with_id(const std::string& id, ISrsResource* conn) override;

    void add_with_name(const std::string& name, ISrsResource* conn) override;

    ISrsResource* at(int index) override;

    ISrsResource* find_by_id(const std::string& id) override;

    ISrsResource* find_by_name(const std::string& name) override;

    void remove(ISrsResource* conn) override;

    void subscribe(ISrsDisposingHandler* handler) override;

    void unsubscribe(ISrsDisposingHandler* handler) override;
};

