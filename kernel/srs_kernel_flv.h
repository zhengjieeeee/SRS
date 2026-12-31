#pragma once

#include <stdint.h>
#include <string>
#include <vector>
#include <sys/uio.h>
#include <sys/uio.h>

#include "srs_core_memory.h"
#include "srs_kernel_buffer.h" 
#include "srs_kernel_error.h"
#include "srs_kernel_packet.h"

#define SRS_FLV_TAG_HEADER_SIZE 11
#define SRS_FLV_PREVIOUS_TAG_SIZE 4

// RTMP Control Message Type
#define RTMP_MSG_SetChunkSize 0x01
#define RTMP_MSG_AbortMessage 0x02
#define RTMP_MSG_Acknowledgement 0x03
#define RTMP_MSG_UserControlMessage 0x04
#define RTMP_MSG_WindowAcknowledgementSize 0x05
#define RTMP_MSG_SetPeerBandwidth 0x06
#define RTMP_MSG_EdgeAndOriginServerCommand 0x07

// RTMP Message Type
#define RTMP_MSG_AMF3CommandMessage 0x11
#define RTMP_MSG_AMF0CommandMessage 0x14

// RTMP Data message Type
#define RTMP_MSG_AMF3DataMessage 0x0F
#define RTMP_MSG_AMF0DataMessage 0x12

// RTMP Shared Object message Type
#define RTMP_MSG_AMF3SharedObjectMessage 0x10
#define RTMP_MSG_AMF0SharedObjectMessage 0x13

// RTMP Audio message Type
#define RTMP_MSG_AudioMessage 0x08

// RTMP Video message Type
#define RTMP_MSG_VideoMessage 0x09

// RTMP Aggregate message Type
#define RTMP_MSG_AggregateMessage 0x16

// CID
#define RTMP_CID_ProtocolControl 0x02
#define RTMP_CID_OverConnection 0x03
#define RTMP_CID_OverConnection2 0x04
#define RTMP_CID_OverStream 0x05
#define RTMP_CID_OverStream2 0x08
#define RTMP_CID_Video 0x06
#define RTMP_CID_Audio 0x07

#define RTMP_EXTENDED_TIMESTAMP 0xFFFFFF

class SrsMessageHeader
{
public:
    SrsMessageHeader();
    ~SrsMessageHeader() = default;

    bool is_audio();
    bool is_video();
    bool is_amf0_command();
    bool is_amf0_data();
    bool is_amf3_command();
    bool is_amf3_data();
    bool is_window_ackledgement_size();
    bool is_ackledgement();
    bool is_set_chunk_size();
    bool is_user_control_message();
    bool is_set_peer_bandwidth();
    bool is_aggregate();

    void initialize_amf0_script(int size, int stream_id);
    void initialize_audio(int size, uint32_t timestamp, int stream_id);
    void initialize_video(int size, uint32_t timestamp, int stream_id);

public:
    int32_t _timestamp_delta;
    int32_t _payload_length;
    int8_t  _message_type;
    int32_t _stream_id;
    int32_t _prefer_cid;
    int64_t _timestamp;
};

class SrsRtmpCommonMessage
{
public:
    SrsRtmpCommonMessage();
    ~SrsRtmpCommonMessage() = default;

    void create_payload(int size);

    srs_error_t create(SrsMessageHeader* header, char* body, int size);

    char* payload();
    int size();

    void to_msg(SrsMediaPacket* msg);

public:
    SrsMessageHeader                _header;
    SrsSharedPtr<SrsMemoryBlock>    _payload;
};

/*
 *  off   size  field                       value to write
 *  ----  ----  --------------              ------------------------------------------------
 *    0     1   TagType                     8 = audio | 9 = video | 18 = script(AMF0)
 *    1     3   DataSize                    N = Data 区字节数（不含 11B 头 / 4B 尾）
 *    4     3   Timestamp                   时间戳毫秒的低 24 位
 *    7     1   TimestampExt                时间戳毫秒的高 8 位（ts = (ext<<24)|raw）
 *    8     3   StreamID                    恒为 0x000000
 *   11     N   Data                        内容由 TagType 决定，见下
 *  11+N    4   PreviousTagSize = 11 + N
*/
class SrsFlvTransmuxer
{
public:
    srs_error_t encode_header(
        bool has_video,
        bool has_audio,
        std::string& out);

    srs_error_t encode_metadata(
        SrsMediaPacket* msg,
        iovec* vec,
        int& cnt);

    srs_error_t encode_audio(
        SrsMediaPacket* msg,
        iovec* vec,
        int& cnt);

    srs_error_t encode_video(
        SrsMediaPacket* msg,
        iovec* vec,
        int& cnt);

    srs_error_t encode_tags(
        const std::vector<SrsMediaPacket*>& msgs,
        iovec* vec,
        int& cnt);

private:
    srs_error_t encode_tag(
        SrsMediaPacket* msg,
        SrsFrameType type,
        iovec* vec,
        int& cnt,
        char* tag_header,
        char* previous_size);

private:
    std::vector<char> _tag_headers;
    std::vector<char> _previous_sizes;
};