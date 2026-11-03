#include "srs_server_source.h"

std::shared_ptr<SrsSourceManager> _global_source_manager = std::make_shared<SrsSourceManager>();

srs_error_t SrsSourceManager::init()
{
    return SRS_SUCCESS;
}

void SrsSourceManager::dispose()
{
    _rtmp_source.clear();
}

void SrsSourceManager::gc()
{
    for (auto it = _rtmp_source.begin(); it != _rtmp_source.end(); ) {
        if (it->second->expired()) {
            it = _rtmp_source.erase(it);
        } else {
            ++it;
        }
    }
}

bool SrsLiveSource::expired()
{
    return true;
}

SrsLiveSource::SrsLiveSource()
    : _can_publish(true)
    , _idle_at(0)
{
}

SrsLiveSource::~SrsLiveSource()
{
}
