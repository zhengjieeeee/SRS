#include "srs_kernel_st.h"
#include "srs_kernel_log.h"
#include "srs_core_ulit.h"

SrsCoroutine::SrsCoroutine(const char* name, std::shared_ptr<St_Coroutine::Scheduler> scheduler)
    : _name(name)
    , _func(nullptr)
    , _scheduler(scheduler)
    , _coro(nullptr)
    , _coro_id("")
    , _err(SRS_SUCCESS)
{
}

SrsCoroutine::~SrsCoroutine()
{
    if (_err != SRS_SUCCESS)
        srs_error_free(_err)
}

srs_error_t SrsCoroutine::start(std::function<void> func, bool joinable, size_t stack_size)
{
    _coro = _scheduler->spawn(std::move(func), joinable, stack_size);
    if (!_coro) {
        LOG_ERROR_KERNEL("st coroutine is nullptr, proto:%s", _name.c_str());
        return _err = srs_error_new(SrsError::NULLPTR, -1, "St Coroutine is nullptr");
    }

    _coro_id = generate_id();

    LOG_TRACE_KERNEL("coroutine is running, id:%s, proto:%s", _coro_id.c_str(), _name.c_str());

    return SRS_SUCCESS;
}

srs_error_t SrsCoroutine::pull()
{
    return _err;
}

void SrsCoroutine::stop()
{
    if (_err == SRS_SUCCESS) {
        _err = srs_error_new(SrsError::Stop, _coro_id, "external stop the coro");
    } else {
        LOG_WARN_KERNEL("external wants to stop the coro but err is not nullptr, last error:%s, proto:%s", 
            SrsError::desc_all(_err).c_str(),
            _name.c_str());
    }
}
