#pragma once

#include <memory>
#include <map>
#include <stdint.h>

#include "srs_kernel_flv.h"
#include "srs_kernel_buffer.h"
#include "srs_protocol_io.h"
#include "srs_protocol_stream.h"

#define RTMP_FMT_TYPE0 0
#define RTMP_FMT_TYPE1 1
#define RTMP_FMT_TYPE2 2

enum class SrsRtmpConnType
{
    Unknown,
    Play,
    Publish,
};

class SrsRtmpCommand
{
public:
    SrsRtmpCommand() = default;
    ~SrsRtmpCommand() = default;

    virtual srs_error_t to_msg(SrsRtmpCommonMessage* msg, int stream_id);

    virtual srs_error_t encode(int& size, char*& payload);

    virtual srs_error_t decode(SrsBuffer* stream);

    virtual int get_prefer_cid();

    virtual int get_message_type();

    virtual int get_size();

    virtual srs_error_t encode_packet(SrsBuffer* stream);
};


struct SrsRtmpHandshakeBytes
{
    SrsRtmpHandshakeBytes();
    ~SrsRtmpHandshakeBytes();

    srs_error_t read_c0c1(ISrsProtocolReadWriter* io);
    srs_error_t read_c2(ISrsProtocolReadWriter* io);
    srs_error_t create_s0s1s2(const char* c1);

    void dispose();

    uint32_t _proxy_real_ip;
    char* _c0c1;
    char* _s0s1s2;
    char* _c2;
};

class SrsRtmpChunkStream
{
public:
    SrsRtmpChunkStream(int cid);
    ~SrsRtmpChunkStream();

public:
    char                    _fmt;
    int                     _cid;
    SrsMessageHeader        _header;
    bool                    _has_extended_timestamp;
    SrsRtmpCommonMessage*   _msg;
    char*                   _writing_pos;
    int64_t                 _msg_count;
    int32_t                 _extended_timestamp;
};

class SrsRtmpProtocol
{
public:
    SrsRtmpProtocol(std::shared_ptr<ISrsProtocolReadWriter>& io);
    ~SrsRtmpProtocol();

    srs_error_t recv_message(SrsRtmpCommonMessage** pkt);

private:
    srs_error_t recv_interlaced_message(SrsRtmpCommonMessage** pkt);

    srs_error_t read_basic_header(char& fmt, int& cid);

    srs_error_t read_message_header(SrsRtmpChunkStream* chunk, char fmt);

    srs_error_t read_message_payload(SrsRtmpChunkStream* chunk, SrsRtmpCommonMessage** msg);

    srs_error_t on_recv_message(SrsRtmpCommonMessage* pkt);

    srs_error_t response_acknowledgement_message();

private:
    struct AckWindowSize
    {
        AckWindowSize() : _window(0), _recv_bytes(0), _sequence_number(0) {}

        uint32_t _window;
        int64_t _recv_bytes;
        uint32_t _sequence_number;
    };

private:
    std::shared_ptr<ISrsProtocolReadWriter> _io;
    SrsStream                               _in_buffer;
    int                                     _in_chunk_size;
    std::vector<SrsRtmpChunkStream*>        _cs_cache;
    std::map<int, SrsRtmpChunkStream*>      _chunk_streams;

    AckWindowSize                           _in_ack_size;
    AckWindowSize                           _out_ack_size;      
};

class SrsRtmpServer
{
public:
    SrsRtmpServer(std::shared_ptr<ISrsProtocolReadWriter>& io);
    ~SrsRtmpServer() = default;

    srs_error_t simple_hand_shake();

    srs_error_t identify_client(SrsRtmpConnType& type, std::string& stream_key, int& stream_id);
    
    srs_error_t recv_message(SrsRtmpCommonMessage** pkt);
    
    srs_error_t send_and_free_messages(const std::vector<SrsMediaPacket*>& msgs, int stream_id);

private:
    srs_error_t do_send_and_free_messages(const std::vector<SrsMediaPacket*>& msgs);

private:
    std::shared_ptr<ISrsProtocolReadWriter> _io;
    std::unique_ptr<SrsRtmpHandshakeBytes> _hand_shake;
    std::unique_ptr<SrsRtmpProtocol> _protocol;
};

class SrsAcknowledgementPacket : public SrsRtmpCommand
{
public:
    SrsAcknowledgementPacket();
    ~SrsAcknowledgementPacket();

    virtual srs_error_t decode(SrsBuffer* stream);

    virtual int get_prefer_cid();

    virtual int get_message_type();

    virtual int get_size();

    virtual srs_error_t encode_packet(SrsBuffer* stream);

public:
    uint32_t _sequence_number;
};