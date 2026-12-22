#pragma once

#include <memory>

#include "srs_protocol_socket.h"
#include "srs_server_conn.h"
#include "srs_server_source_manager.h"
#include "rtmp/srs_protocol_rtmp_stack.h"

class SrsRtmpConn : public ISrsConn
{
public:
    SrsRtmpConn(std::shared_ptr<ISrsProtocolReadWriter> io);
    ~SrsRtmpConn();

    srs_error_t start() override;

    // ISrsCoroutineHandler
    void stop(const std::string& reason) override;

    // ISrsResource
    const std::string& get_id() override;

    const std::string& desc() override;
    
private:
    // ISrsCoroutineHandler
    void loop() override;
    void recv_loop(SrsCoroutine* coro);
    void play_loop();

    // SrsRtmpConn
    srs_error_t handle_message(SrsRtmpCommonMessage* pkt, SrsCoroutine* coro);

private:
    std::string                             _id;
    std::string                             _stream_key;
    std::unique_ptr<SrsCoroutine>           _coro;
    std::unique_ptr<SrsCoroutine>           _recv_coro;
    std::unique_ptr<SrsRtmpServer>          _rtmp;
    std::shared_ptr<SrsLiveConsumer>        _consumer;
    std::shared_ptr<SrsLiveSource>          _source;

    SrsRtmpConnType                         _type;
    int                                     _stream_id;
    int64_t                                 _msg_count;
    int64_t                                 _video_count;
    int64_t                                 _audio_count;

    uint8_t                                 _msg_for_yield;
};