#include <algorithm>

#include "srs_kernel_resource.h"
#include "srs_kernel_log.h"

std::shared_ptr<SrsResourceManager> _global_resource_manager = std::make_shared<SrsResourceManager>();

srs_error_t ISrsResourceManager::start()
{
    return SRS_SUCCESS;
}

// ISrsCoroutineHandler
void SrsResourceManager::loop()
{
    LOG_TRACE_KERNEL("SrsResourceManager loop start, coro id:%s", _coro->get_id().c_str());

    srs_error_t err = SRS_SUCCESS;

    while (true)
    {
        err = _coro->pull();
        if (err != SRS_SUCCESS) {
            LOG_TRACE_KERNEL("SrsResourceManager loop interrupt, coro id:%s, desc:%s", _coro->get_id().c_str(), SrsError::desc_all(err).c_str());
            srs_error_free(err);
            break;
        }

        while (!_zombies.empty()) {
            clear();
        }
        
        _cond.wait();
    }
    
    LOG_TRACE_KERNEL("SrsResourceManager loop stop, coro id:%s", _coro->get_id().c_str());    
} 

void SrsResourceManager::stop(const std::string& reason)
{
    if (!_coro) 
        return;

    _coro->stop(reason);

    _cond.signal();
} 

// ISrsResourceManager
srs_error_t SrsResourceManager::start()
{
    srs_error_t err = SRS_SUCCESS;

    if (_coro) {
        return srs_error_new(COROUTINE_START_FAILED, _coro->get_id(), 
                             "SrsResourceManager coro is not nullptr");
    }

    _coro = std::make_unique<SrsCoroutine>("SrsResourceManager");
    err = _coro->start(std::bind(&SrsResourceManager::loop, this));
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, COROUTINE_START_FAILED, _coro->get_id(), "SrsResourceManager start the coro failed");
    }

    return err;
} 

bool SrsResourceManager::empty()
{
    return _conns.empty();
} 

size_t SrsResourceManager::size()
{
    return _conns.size();
} 

void SrsResourceManager::add(ISrsResource* conn, bool* exists)
{
    if (std::find(_conns.begin(), _conns.end(), conn) == _conns.end()) {
        _conns.push_back(conn);
    } else if (exists) {
        *exists = true;
    }
}

void SrsResourceManager::add_with_id(const std::string& id, ISrsResource* conn)
{
    add(conn);
    _conn_id[id] = conn;
} 

void SrsResourceManager::add_with_name(const std::string& name, ISrsResource* conn)
{
    add(conn);
    _conn_name[name] = conn;
} 

ISrsResource* SrsResourceManager::at(int index)
{
    if (index >= _conns.size()) 
        return nullptr;
    return _conns[index];
} 

ISrsResource* SrsResourceManager::find_by_id(const std::string& id)
{
    auto it = _conn_id.find(id);
    if (it == _conn_id.end())
        return nullptr;

    return it->second;
} 

ISrsResource* SrsResourceManager::find_by_name(const std::string& name)
{
    auto it = _conn_name.find(name);
    if (it == _conn_name.end())
        return nullptr;

    return it->second;
} 

void SrsResourceManager::remove(ISrsResource* conn)
{
    _removing = true;
    do_remove(conn);
    _removing = false;
} 

void SrsResourceManager::do_remove(ISrsResource* conn)
{
    if (std::find(_zombies.begin(), _zombies.end(), conn) != _zombies.end())
        return;

    _zombies.push_back(conn);

    auto handlers = _handlers;
    for (auto& h : handlers) {
        if (std::find(_unsubs.begin(), _unsubs.end(), h) != _unsubs.end()) 
            continue;

        h->on_before_dispose(conn);
    }

    _cond.signal();
}

void SrsResourceManager::clear()
{
    if (_zombies.empty()) {
        return;
    }

    if (!_removing && !_unsubs.empty()) {
        _unsubs.clear();
    }

    std::vector<ISrsResource*> copy;
    copy.swap(_zombies);

    for (auto* conn : copy) {
        dispose(conn);
    }

    for (auto* conn : copy) {
        delete conn;
    }
}

void SrsResourceManager::dispose(ISrsResource* conn)
{    
    for (auto it = _conn_name.begin(); it != _conn_name.end();) {
        if (it->second != conn) {
            ++it;
        } else {
            it = _conn_name.erase(it);
        }
    }

    for (auto it = _conn_id.begin(); it != _conn_id.end();) {
        if (it->second != conn) {
            ++it;
        } else {
            it = _conn_id.erase(it);
        }
    }

    auto it = std::find(_conns.begin(), _conns.end(), conn);
    if (it != _conns.end()) {
        _conns.erase(it);
    }

    auto handlers = _handlers;
    for (auto* h : handlers) {
        if (std::find(_unsubs.begin(), _unsubs.end(), h) != _unsubs.end()) {
            continue;
        }
        h->on_disposing(conn);
    }
}

void SrsResourceManager::subscribe(ISrsDisposingHandler* handler)
{
    if (std::find(_handlers.begin(), _handlers.end(), handler) == _handlers.end()) {
        _handlers.push_back(handler);
    }

    auto it = std::find(_unsubs.begin(), _unsubs.end(), handler);
    if (it != _unsubs.end()) {
        _unsubs.erase(it);
    }
}

void SrsResourceManager::unsubscribe(ISrsDisposingHandler* handler)
{
    auto it = std::find(_handlers.begin(), _handlers.end(), handler);
    if (it != _handlers.end()) {
        _handlers.erase(it);
    }

    if (std::find(_unsubs.begin(), _unsubs.end(), handler) == _unsubs.end()) {
        _unsubs.push_back(handler);
    }
} 