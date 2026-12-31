#include <chrono>

#include "srs_core_config.h"
#include "srs_server_source.h"

SrsMessageQueue::SrsMessageQueue()
    : _max_queue_size(0)
    , _av_start_time(0)
    , _av_end_time(0)
{
}

SrsMessageQueue::~SrsMessageQueue()
{
    clear();
}

size_t SrsMessageQueue::size() const
{
    return _msgs.size();
}

uint32_t SrsMessageQueue::duration_ms() const
{
    if (_av_start_time == 0 || _av_end_time == 0 || _av_end_time <= _av_start_time) {
        return 0;
    }

    return _av_end_time - _av_start_time;
}

bool SrsMessageQueue::empty() const
{
    return _msgs.empty();
}

void SrsMessageQueue::set_max_queue_size(size_t size)
{
    _max_queue_size = size;
}

srs_error_t SrsMessageQueue::enqueue(SrsMediaPacket* msg)
{
    if (!msg) {
        return srs_error_new(NULL_PTR, "message is nullptr");
    }

    if (_max_queue_size > 0 && _msgs.size() >= _max_queue_size) {
        return srs_error_new(FULL, "queue is full, size=%zu", _max_queue_size);
    }

    _msgs.push_back(msg);

    if (msg->is_av()) {
        uint32_t timestamp = msg->_timestamp > 0 ? static_cast<uint32_t>(msg->_timestamp) : 0;

        if (timestamp != 0 || _av_end_time == 0) {
            if (_av_start_time == 0) {
                _av_start_time = timestamp;
            }
            _av_end_time = timestamp;
        }
    }

    return SRS_SUCCESS;
}

srs_error_t SrsMessageQueue::dump_packets(std::vector<SrsMediaPacket*>& msgs, size_t max_count)
{
    size_t count = _msgs.size();
    if (count == 0) {
        return SRS_SUCCESS;
    }

    if (max_count > 0 && count > max_count) {
        count = max_count;
    }

    msgs.insert(msgs.end(), _msgs.begin(), _msgs.begin() + count);
    _msgs.erase(_msgs.begin(), _msgs.begin() + count);

    _av_start_time = 0;
    _av_end_time = 0;

    for (SrsMediaPacket* msg : _msgs) {
        if (!msg->is_av()) {
            continue;
        }

        uint32_t timestamp = msg->_timestamp > 0 ? static_cast<uint32_t>(msg->_timestamp) : 0;
        if (timestamp == 0 && _av_end_time != 0) {
            continue;
        }

        if (_av_start_time == 0) {
            _av_start_time = timestamp;
        }
        _av_end_time = timestamp;
    }

    return SRS_SUCCESS;
}

void SrsMessageQueue::clear()
{
    free_msgs();
    _msgs.clear();

    _av_start_time = 0;
    _av_end_time = 0;
}

void SrsMessageQueue::shrink()
{
    if (_msgs.empty()) {
        return;
    }

    SrsMediaPacket* video_sh = nullptr;
    SrsMediaPacket* audio_sh = nullptr;

    for (SrsMediaPacket* msg : _msgs) {
        bool is_video_sh = false;
        bool is_audio_sh = false;

        if (msg && msg->size() >= 2) {
            const uint8_t* p = reinterpret_cast<const uint8_t*>(msg->payload());

            if (msg->is_video()) {
                is_video_sh = (p[0] & 0x0f) == 7 && p[1] == 0;
            } else if (msg->is_audio()) {
                is_audio_sh = (p[0] >> 4) == 10 && p[1] == 0;
            }
        }

        if (is_video_sh) {
            delete video_sh;
            video_sh = msg;
            continue;
        }

        if (is_audio_sh) {
            delete audio_sh;
            audio_sh = msg;
            continue;
        }

        delete msg;
    }

    _msgs.clear();
    _av_start_time = _av_end_time;

    if (video_sh) {
        video_sh->_timestamp = _av_end_time;
        _msgs.push_back(video_sh);
    }

    if (audio_sh) {
        audio_sh->_timestamp = _av_end_time;
        _msgs.push_back(audio_sh);
    }
}

void SrsMessageQueue::free_msgs()
{
    for (SrsMediaPacket* msg : _msgs) {
        delete msg;
    }
}

SrsLiveConsumer::SrsLiveConsumer(SrsLiveSource* source)
    : _source(source)
    , _paused(false)
    , _last_pkt_time(0)
    , _last_pkt_correct_time(0)
{
}

SrsLiveConsumer::~SrsLiveConsumer()
{
}

srs_error_t SrsLiveConsumer::enqueue(SrsMediaPacket* msg)
{
    srs_error_t err = SRS_SUCCESS;

    if (!msg) {
        return srs_error_new(NULL_PTR, "message is nullptr");
    }

    SrsMediaPacket* cp = msg->copy();

    correct_jitter(cp);

    if ((err = _queue.enqueue(cp)) != SRS_SUCCESS) {
        delete cp;
        return srs_error_wrap(err, ENQUEUE_FAILED, "enqueue message failed");
    }

    return err;
}

srs_error_t SrsLiveConsumer::dump_packets(std::vector<SrsMediaPacket*>& msgs, int max_count)
{
    srs_error_t err = SRS_SUCCESS;

    if (_paused) {
        return err;
    }

    if ((err = _queue.dump_packets(msgs, max_count)) != SRS_SUCCESS) {
        return srs_error_wrap(err, ENQUEUE_FAILED, "dump packets failed, source_id=%s, max_count=%d", _source->source_id().c_str(), max_count);
    }

    return err;
}

void SrsLiveConsumer::on_play_client_pause(bool is_pause)
{
    _paused = is_pause;
}

void SrsLiveConsumer::correct_jitter(SrsMediaPacket* msg)
{
    if (!msg) return;

    if (!msg->is_av()) {
        msg->_timestamp = 0;
        return;
    }

    uint32_t timestamp = msg->_timestamp > 0 ? static_cast<uint32_t>(msg->_timestamp) : 0;
    int64_t delta = static_cast<int64_t>(timestamp) - static_cast<int64_t>(_last_pkt_time);

    const int64_t max_jitter_ms = 250;
    const int64_t default_frame_ms = 10;

    if (delta < -max_jitter_ms || delta > max_jitter_ms) {
        delta = default_frame_ms;
    }

    int64_t corrected = static_cast<int64_t>(_last_pkt_correct_time) + delta;
    if (corrected < 0) {
        corrected = 0;
    }

    _last_pkt_correct_time = static_cast<uint32_t>(corrected);
    _last_pkt_time = timestamp;
    msg->_timestamp = _last_pkt_correct_time;
}

SrsLiveSource::SrsLiveSource()
    : _can_publish(true)
    , _idle_at(0)
    , _drv(nullptr)
{
    _idle_at = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()
        ).count()
    );
}

SrsLiveSource::~SrsLiveSource()
{
    _consumers.clear();

    for (SrsMediaPacket* msg : _gop_cache) {
        delete msg;
    }
    _gop_cache.clear();
}

bool SrsLiveSource::expired()
{
    if (!_can_publish) {
        return false;
    }

    if (!_consumers.empty()) {
        return false;
    }

    if (_idle_at == 0) {
        return false;
    }

    uint64_t now = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()
        ).count()
    );

    const uint64_t cleanup_delay_ms = 3000;
    return now >= _idle_at + cleanup_delay_ms;
}

srs_error_t SrsLiveSource::on_publish(SrsDvrConfig& config, const std::string& source_id)
{
    if (!_can_publish) {
        return srs_error_new(EXISTS, "stream is already publishing, source_id:%s", _source_id.c_str());
    }

    _drv_config = config;

    if (_drv_config.enabled) {
        if (_drv_config.format == SrsDvrFormat::FLV) {
            _drv = std::make_unique<SrsFlvSegmenter>();
        } else {
            _drv = std::make_unique<SrsFMp4Segmenter>();
        }
    }

    _source_id = source_id;
    _can_publish = false;
    _idle_at = 0;

    return SRS_SUCCESS;
}

void SrsLiveSource::on_unpublish()
{
    if (_can_publish) {
        return;
    }

    _can_publish = true;
    _source_id.clear();

    for (SrsMediaPacket* msg : _gop_cache) {
        delete msg;
    }
    _gop_cache.clear();

    if (_consumers.empty()) {
        _idle_at = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch()
            ).count()
        );
    }
}

srs_error_t SrsLiveSource::on_audio(SrsMediaPacket* msg)
{
    srs_error_t err = SRS_SUCCESS;

    if (!msg) {
        return srs_error_new(NULL_PTR, "message is nullptr, source id:%s", _source_id.c_str());
    }

    for (auto& consumer : _consumers) {
        if ((err = consumer->enqueue(msg)) != SRS_SUCCESS) {
            return srs_error_wrap(err, ENQUEUE_FAILED, "consumer enqueue failed, source id:%s", _source_id.c_str());
        }
    }

    if (_drv_config.enabled) {
        if ((err = _drv->write_audio(msg)) != SRS_SUCCESS) {
            return srs_error_wrap(err, WRITE_FAILED, "drv write audio failed, source id:%s", _source_id.c_str());
        }
    }

    bool is_sequence_header = false;

    if (msg->size() >= 2) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(msg->payload());
        is_sequence_header = (p[0] >> 4) == 10 && p[1] == 0;
    }

    if (is_sequence_header) {
        return err;
    }

    const size_t max_gop_cache_size = 128;
    if (_gop_cache.size() >= max_gop_cache_size) {
        delete _gop_cache.front();
        _gop_cache.erase(_gop_cache.begin());
    }

    _gop_cache.push_back(msg->copy());

    return err;
}

srs_error_t SrsLiveSource::on_video(SrsMediaPacket* msg, bool is_sequence_header)
{
    if (!msg) {
        return srs_error_new(NULL_PTR, "message is nullptr");
    }

    for (auto& consumer : _consumers) {
        srs_error_t err = consumer->enqueue(msg);
        if (err != SRS_SUCCESS) {
            return err;
        }
    }

    if (is_sequence_header) {
        return SRS_SUCCESS;
    }

    bool is_keyframe = false;

    if (msg->size() >= 2) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(msg->payload());
        is_keyframe = (p[0] >> 4) == 1 && (p[0] & 0x0f) == 7 && p[1] == 1;
    }

    if (is_keyframe) {
        for (SrsMediaPacket* cached : _gop_cache) {
            delete cached;
        }
        _gop_cache.clear();
    }

    const size_t max_gop_cache_size = 128;
    if (_gop_cache.size() >= max_gop_cache_size) {
        delete _gop_cache.front();
        _gop_cache.erase(_gop_cache.begin());
    }

    _gop_cache.push_back(msg->copy());

    return SRS_SUCCESS;
}

srs_error_t SrsLiveSource::on_metadata(SrsMediaPacket* msg)
{
    if (!msg) {
        return srs_error_new(NULL_PTR, "message is nullptr");
    }

    for (auto& consumer : _consumers) {
        srs_error_t err = consumer->enqueue(msg);
        if (err != SRS_SUCCESS) {
            return err;
        }
    }

    return SRS_SUCCESS;
}

srs_error_t SrsLiveSource::create_consumer(std::shared_ptr<SrsLiveConsumer>& consumer)
{
    std::shared_ptr<SrsLiveConsumer> created(new SrsLiveConsumer(this));

    for (SrsMediaPacket* msg : _gop_cache) {
        srs_error_t err = created->enqueue(msg);
        if (err != SRS_SUCCESS) {
            return err;
        }
    }

    _consumers.push_back(created);
    consumer = created;
    _idle_at = 0;

    return SRS_SUCCESS;
}

void SrsLiveSource::remove_consumer(SrsLiveConsumer* consumer)
{
    if (!consumer) {
        return;
    }

    for (auto it = _consumers.begin(); it != _consumers.end(); ++it) {
        if (it->get() == consumer) {
            _consumers.erase(it);
            break;
        }
    }

    if (_consumers.empty() && _can_publish) {
        _idle_at = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch()
            ).count()
        );
    }
}
