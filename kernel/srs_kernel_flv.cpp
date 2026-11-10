#include <string.h>

#include "srs_kernel_flv.h"

SrsMessageHeader::SrsMessageHeader()
    : _timestamp_delta(0)
    , _payload_length(0)
    , _message_type(0)
    , _stream_id(0)
    , _prefer_cid(0)
    , _timestamp(0)
{
}

bool SrsMessageHeader::is_audio()
{
    return _message_type == RTMP_MSG_AudioMessage;
}

bool SrsMessageHeader::is_video()
{
    return _message_type == RTMP_MSG_VideoMessage;
}

bool SrsMessageHeader::is_amf0_command()
{
    return _message_type == RTMP_MSG_AMF0CommandMessage;
}

bool SrsMessageHeader::is_amf0_data()
{
    return _message_type == RTMP_MSG_AMF0DataMessage;
}

bool SrsMessageHeader::is_amf3_command()
{
    return _message_type == RTMP_MSG_AMF3CommandMessage;
}

bool SrsMessageHeader::is_amf3_data()
{
    return _message_type == RTMP_MSG_AMF3DataMessage;
}

bool SrsMessageHeader::is_window_ackledgement_size()
{
    return _message_type == RTMP_MSG_WindowAcknowledgementSize;
}

bool SrsMessageHeader::is_ackledgement()
{
    return _message_type == RTMP_MSG_Acknowledgement;
}

bool SrsMessageHeader::is_set_chunk_size()
{
    return _message_type == RTMP_MSG_SetChunkSize;
}

bool SrsMessageHeader::is_user_control_message()
{
    return _message_type == RTMP_MSG_UserControlMessage;
}

bool SrsMessageHeader::is_set_peer_bandwidth()
{
    return _message_type == RTMP_MSG_SetPeerBandwidth;
}

bool SrsMessageHeader::is_aggregate()
{
    return _message_type == RTMP_MSG_AggregateMessage;
}

void SrsMessageHeader::initialize_amf0_script(int size, int stream_id)
{
    _message_type    = RTMP_MSG_AMF0DataMessage;
    _payload_length  = (int32_t)size;
    _timestamp_delta = 0;
    _timestamp       = 0;
    _stream_id       = (int32_t)stream_id;
    _prefer_cid      = RTMP_CID_OverConnection2;
}

void SrsMessageHeader::initialize_audio(int size, uint32_t timestamp, int stream_id)
{
    _message_type    = RTMP_MSG_AudioMessage;
    _payload_length  = (int32_t)size;
    _timestamp_delta = (int32_t)timestamp;
    _timestamp       = (int64_t)timestamp;
    _stream_id       = (int32_t)stream_id;
    _prefer_cid      = RTMP_CID_Audio;
}

void SrsMessageHeader::initialize_video(int size, uint32_t timestamp, int stream_id)
{
    _message_type    = RTMP_MSG_VideoMessage;
    _payload_length  = (int32_t)size;
    _timestamp_delta = (int32_t)timestamp;
    _timestamp       = (int64_t)timestamp;
    _stream_id       = (int32_t)stream_id;
    _prefer_cid      = RTMP_CID_Video;
}

SrsRtmpCommonMessage::SrsRtmpCommonMessage()
    : _payload(nullptr)
{
}

void SrsRtmpCommonMessage::create_payload(int size)
{
    _payload = SrsSharedPtr<SrsMemoryBlock>(new SrsMemoryBlock(new char[size], size));
}

srs_error_t SrsRtmpCommonMessage::create(SrsMessageHeader* header, char* body, int size)
{
    if (size < 0) {
        return srs_error_new(PARSE_FAILED, "", "create message size=%d", size);
    }

    char* data = new char[size];
    memcpy(data, body, size);
    _payload = SrsSharedPtr<SrsMemoryBlock>(new SrsMemoryBlock(data, size));

    if (header) {
        _header = *header;
    }

    return SRS_SUCCESS;
}

char* SrsRtmpCommonMessage::payload()
{
    return _payload.get() ? _payload->data() : nullptr;
}

int SrsRtmpCommonMessage::size()
{
    return _payload.get() ? (int)_payload->size() : 0;
}

void SrsRtmpCommonMessage::to_msg(SrsMediaPacket* msg)
{
    msg->_payload     = _payload;
    msg->_timestamp   = _header._timestamp;
    msg->_stream_id   = _header._stream_id;
    msg->_prefer_cid  = _header._prefer_cid;
    msg->_type        = (SrsFrameType)_header._message_type;
}
