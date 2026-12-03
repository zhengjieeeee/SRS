#pragma once

#include <memory>
#include <functional>
#include <string>

#include "3rdparty/St_Coroutine/inc/st_scheduler.h"
#include "3rdparty/St_Coroutine/inc/st_sync.h"
#include "srs_kernel_error.h"
#include "srs_core_memory.h"

class ISrsCoroutineHandler
{
public:
    ISrsCoroutineHandler() = default;
    virtual ~ISrsCoroutineHandler();

    virtual void loop() = 0;

    virtual void stop(const std::string& reason) = 0;
};

std::string srs_get_current_coro_id();

class SrsCoroutine
{
public:
    SrsCoroutine(const std::string& name);
    ~SrsCoroutine();

    srs_error_t start(std::function<void()> func, bool joinable = true, size_t stack_size = 64 * 1024);

    srs_error_t pull();

    void stop(const std::string& reason);

    bool alive();

    std::string get_id();

    void yeild();
    
private:
    std::string                  _name;
    std::function<void()>        _func;
    St_Coroutine::Scheduler*     _scheduler;
    St_Coroutine::Coroutine*     _coro;
    srs_error_t                  _err;
};