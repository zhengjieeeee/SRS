#pragma once

#include <stdint.h>
#include <memory>
#include <string>
#include <vector>

#include "srs_core_memory.h"
#include "srs_kernel_error.h"
#include "srs_kernel_packet.h"
#include "srs_protocol_socket.h"

class SrsLiveSource;

class SrsSourceDvr
{
public:
    SrsSourceDvr();
    ~SrsSourceDvr();

    srs_error_t init(const std::string& stream_id);

    srs_error_t on_metadata(SrsMediaPacket* msg);
    srs_error_t on_audio(SrsMediaPacket* msg);
    srs_error_t on_video(SrsMediaPacket* msg);

    srs_error_t close();
    
private:
    std::string _stream_id;
    std::string _file_path;
    bool        _opened;
    int         _fd;
};

class SrsMessageQueue
{
public:
    SrsMessageQueue();
    ~SrsMessageQueue();

    size_t      size() const;
    uint32_t duration_ms() const;
    bool     empty() const;

    void set_max_queue_size(size_t size);

    srs_error_t enqueue(SrsMediaPacket* msg);
    srs_error_t dump_packets(std::vector<SrsMediaPacket*>& msgs, size_t max_count);
    void        clear();

private:
    void shrink();
    void free_msgs();

private:
    std::vector<SrsMediaPacket*> _msgs;
    size_t                       _max_queue_size;
    uint32_t                     _av_start_time;
    uint32_t                     _av_end_time;
};

class SrsLiveConsumer
{
public:
    SrsLiveConsumer(SrsLiveSource* source);
    ~SrsLiveConsumer();

    srs_error_t enqueue(SrsMediaPacket* msg);

    srs_error_t dump_packets(std::vector<SrsMediaPacket*>& msgs, int max_count);

    void on_play_client_pause(bool is_pause);

private:
    void correct_jitter(SrsMediaPacket* msg);

private:
    SrsLiveSource*  _source;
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
    srs_error_t create_consumer(std::shared_ptr<SrsLiveConsumer>& consumer);
    void        remove_consumer(SrsLiveConsumer* consumer);

    srs_error_t on_publish(const std::string& source_id);
    void        on_unpublish();

    std::string source_id() const { return _source_id; }
    
private:
    std::string                                _source_id;
    bool                                       _can_publish;
    uint64_t                                   _idle_at;
    std::vector<std::shared_ptr<SrsLiveConsumer>> _consumers;
    std::vector<SrsMediaPacket*>               _gop_cache;
};
