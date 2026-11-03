#pragma once

#include <stdint.h>
#include <string>
#include <vector>

#include "srs_core_memory.h"
#include "srs_kernel_error.h"

enum SrsMediaType
{
    SRS_MEDIA_TYPE_AUDIO    = 8,
    SRS_MEDIA_TYPE_VIDEO    = 9,
    SRS_MEDIA_TYPE_METADATA = 18,
};

class SrsMediaPacket
{
public:
    SrsMediaPacket();
    ~SrsMediaPacket();

    SrsMediaPacket(const SrsMediaPacket&) = delete;
    SrsMediaPacket& operator=(const SrsMediaPacket&) = delete;

    SrsMediaPacket* copy();

    bool is_audio() const;
    bool is_video() const;
    bool is_av() const;
    bool is_sequence_header() const;

public:
    int      _type;       // SrsMediaType
    uint32_t _timestamp;  // ms
    char*    _payload;
    int      _size;
};

class SrsMessageQueue
{
public:
    SrsMessageQueue();
    ~SrsMessageQueue();

    int      size() const;
    uint32_t duration_ms() const;
    bool     empty() const;

    void set_queue_size(int queue_ms);

    srs_error_t enqueue(SrsMediaPacket* msg);
    srs_error_t dump_packets(std::vector<SrsMediaPacket*>& msgs, int max_count);
    void        clear();

private:
    void shrink();
    void free_msgs();

private:
    std::vector<SrsMediaPacket*> _msgs;
    int                          _queue_size_ms;
    uint32_t                     _start_time;
    uint32_t                     _end_time;
};

class SrsLiveConsumer
{
public:
    SrsLiveConsumer(ISrsSource* source);
    ~SrsLiveConsumer();

    srs_error_t enqueue(SrsMediaPacket* msg);

    srs_error_t dump_packets(std::vector<SrsMediaPacket*>& msgs, int max_count);

    void on_play_client_pause(bool is_pause);

private:
    void correct_jitter(SrsMediaPacket* msg);

private:
    ISrsSource*     _source;
    SrsMessageQueue _queue;
    bool            _paused;

    uint32_t        _last_pkt_time;
    uint32_t        _last_pkt_correct_time;
};

class SrsLiveSource
{
public:
    SrsLiveSource();
    ~SrsLiveSource();

    bool expired();

    // Publisher side.
    srs_error_t on_audio(SrsMediaPacket* msg);
    srs_error_t on_video(SrsMediaPacket* msg, bool is_sequence_header);
    srs_error_t on_metadata(SrsMediaPacket* msg);

    // Player side.
    srs_error_t create_consumer(SrsSharedPtr<SrsLiveConsumer>& consumer);
    void        remove_consumer(SrsLiveConsumer* consumer);

    srs_error_t on_publish(const std::string& source_id);
    void        on_unpublish();

private:
    std::string                                _source_id;
    bool                                       _can_publish;
    uint64_t                                   _idle_at;
    std::vector<SrsSharedPtr<SrsLiveConsumer>> _consumers;
    std::vector<SrsMediaPacket*>               _gop_cache;
};
