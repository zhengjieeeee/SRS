#pragma once

#include <string>
#include <memory>
#include <vector>
#include <unordered_map>

#include "srs_kernel_error.h"
#include "srs_kernel_st.h"

class ISrsResource
{
public:
    ISrsResource() = default;
    virtual ~ISrsResource() = default;

    virtual const std::string& get_id() = 0;

    virtual const std::string& desc() = 0;
};

class ISrsDisposingHandler
{
public:
    ISrsDisposingHandler() = default;
    virtual ~ISrsDisposingHandler() = default;

    virtual void on_before_dispose(ISrsResource* resource) = 0;

    virtual void on_disposing(ISrsResource* resource) = 0;
};

class ISrsResourceManager
{
public:
    ISrsResourceManager() = default;
    virtual ~ISrsResourceManager() = default;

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

class SrsResourceManager : public ISrsCoroutineHandler, public ISrsResourceManager
{
public:
    SrsResourceManager() = default;
    ~SrsResourceManager() = default;

    // ISrsCoroutineHandler
    void loop() override;

    void stop(const std::string& reason) override;

    // ISrsResourceManager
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

private:
    void do_remove(ISrsResource* conn);
    void clear();
    void dispose(ISrsResource* conn);

private:
    std::unique_ptr<SrsCoroutine>                       _coro;
    St_Coroutine::Cond                                  _cond;
    std::vector<ISrsDisposingHandler*>                  _handlers;
    std::vector<ISrsDisposingHandler*>                  _unsubs;
    bool                                                _removing;
    std::vector<ISrsResource*>                          _zombies;
    std::vector<ISrsResource*>                          _conns;
    std::unordered_map<std::string, ISrsResource*>      _conn_id;
    std::unordered_map<std::string, ISrsResource*>      _conn_name;
};

extern std::shared_ptr<SrsResourceManager> _global_resource_manager;