#pragma once

#include <memory>

#include "srs_kernel_resource.h"
#include "srs_kernel_st.h"
#include "srs_protocol_socket.h"
#include "srs_server_source.h"
#include "rtmp/srs_protocol_rtmp_stack.h"

class SrsRtmpConn : public ISrsCoroutineHandler, public ISrsResource
{
public:
    SrsRtmpConn(std::shared_ptr<ISrsProtocolReadWriter> io);
    ~SrsRtmpConn();

    srs_error_t start();

    // ISrsCoroutineHandler
    void stop(const std::string& reason) override;

    // ISrsResource
    const std::string& get_id() override;

    const std::string& desc() override;
    
private:
    // ISrsCoroutineHandler
    void loop() override;
    void publish_loop();
    void play_loop();

    // SrsRtmpConn
    srs_error_t consume(SrsRtmpCommonMessage* pkt);
    srs_error_t handle_message(SrsRtmpCommonMessage* pkt);
    srs_error_t publish_message(SrsRtmpCommonMessage* pkt);

private:
    std::string                             _id;
    std::unique_ptr<SrsCoroutine>           _coro;
    std::unique_ptr<SrsRtmpServer>          _rtmp;
    std::shared_ptr<SrsLiveConsumer>        _consumer;
    std::shared_ptr<SrsLiveSource>          _source;

    int                                     _stream_id;
    int64_t                                 _msg_count;
    int64_t                                 _video_count;
    int64_t                                 _audio_count;

    uint8_t                                 _msg_for_yield;
};