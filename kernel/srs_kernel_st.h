#pragma once

#include <memory>
#include <functional>

#include "3rdparty/St_Coroutine/inc/st_scheduler.h"
#include "srs_kernel_error.h"
#include "srs_core_memory.h"

class ISrsCoroutineHandler
{
public:
    ISrsCoroutineHandler() = default;
    virtual ~ISrsCoroutineHandler();

    virtual void loop() = 0;

    virtual void stop();
};

class SrsCoroutine
{
public:
    SrsCoroutine(const char* name, std::shared_ptr<St_Coroutine::Scheduler> scheduler);
    ~SrsCoroutine();

    srs_error_t start(std::function<void> func, bool joinable, size_t stack_size);

    srs_error_t pull();

    void stop();

private:
    std::string                  _name;
    std::function<void>          _func;
    std::shared_ptr<scheduler>   _scheduler;
    St_Coroutine::Coroutine*     _coro;
    std::string                  _coro_id;
    srs_error_t                  _err;
};