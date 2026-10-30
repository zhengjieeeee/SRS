#include "srs_kernel_st.h"
#include "srs_kernel_log.h"
#include "srs_core_ulit.h"

ISrsCoroutineHandler::~ISrsCoroutineHandler() = default;

SrsCoroutine::SrsCoroutine(const std::string& name)
    : _name(name)
    , _func(nullptr)
    , _scheduler(St_Coroutine::Scheduler::get())
    , _coro(nullptr)
    , _coro_id("")
    , _err(SRS_SUCCESS)
{
}

SrsCoroutine::~SrsCoroutine()
{
    if (_err != SRS_SUCCESS)
        srs_error_free(_err);

    // _coro is handled by scheduler
}

srs_error_t SrsCoroutine::start(std::function<void()> func, bool joinable, size_t stack_size)
{
    _coro = _scheduler->spawn(std::move(func), joinable, stack_size);
    if (!_coro) {
        _coro_id = "";
        LOG_ERROR_KERNEL("st coroutine is nullptr, name:%s", _name.c_str());
        return _err = srs_error_new(NULL_PTR, _coro_id, "St Coroutine is nullptr");
    }

    _coro_id = generate_id();

    LOG_TRACE_KERNEL("coroutine is running, id:%s, name:%s", _coro_id.c_str(), _name.c_str());

    return SRS_SUCCESS;
}

srs_error_t SrsCoroutine::pull()
{
    return _err;
}

void SrsCoroutine::stop(const std::string& reason)
{
    if (_err == SRS_SUCCESS) {
        _err = srs_error_new(STOP, _coro_id, "external stop the coro, reason:%s", reason.c_str());
    } else {
        LOG_WARN_KERNEL("external wants to stop the coro but err is not nullptr, reason:%s, last error:%s, name:%s",
            reason.c_str(), 
            SrsError::desc_all(_err).c_str(),
            _name.c_str());
    }
}

bool SrsCoroutine::alive()
{
    return _coro != nullptr;
}

std::string SrsCoroutine::get_id()
{
    return _coro_id;
}