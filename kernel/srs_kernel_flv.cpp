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
        return srs_error_new(PARSE_FAILED, "invalid message size:%d", size);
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


srs_error_t SrsFlvTransmuxer::encode_header(bool has_video, bool has_audio, std::string& out)
{
    out.clear();
    out.append("FLV", 3);
    out.push_back(1);
    out.push_back(static_cast<char>((has_audio ? 0x04 : 0) | (has_video ? 0x01 : 0)));
    out.append("\0\0\0\x09", 4);
    out.append("\0\0\0\0", 4);

    return SRS_SUCCESS;
}

srs_error_t SrsFlvTransmuxer::encode_metadata(SrsMediaPacket* msg, std::string& out)
{
    return encode_tag(msg, SrsFrameType_Script, out);
}

srs_error_t SrsFlvTransmuxer::encode_audio(SrsMediaPacket* msg, std::string& out)
{
    if (!msg || !msg->is_audio()) {
        return srs_error_new(HTTP_VAILD_REQUEST, "message is not audio");
    }

    return encode_tag(msg, SrsFrameType_Audio, out);
}

srs_error_t SrsFlvTransmuxer::encode_video(SrsMediaPacket* msg, std::string& out)
{
    if (!msg || !msg->is_video()) {
        return srs_error_new(HTTP_VAILD_REQUEST, "message is not video");
    }

    return encode_tag(msg, SrsFrameType_Video, out);
}

srs_error_t SrsFlvTransmuxer::encode_tags(const std::vector<SrsMediaPacket*>& msgs, std::string& out)
{
    out.clear();

    for (SrsMediaPacket* msg : msgs) {
        std::string tag;
        srs_error_t err = SRS_SUCCESS;

        if (msg && msg->is_audio()) {
            err = encode_audio(msg, tag);
        } else if (msg && msg->is_video()) {
            err = encode_video(msg, tag);
        } else {
            err = encode_metadata(msg, tag);
        }

        if (err != SRS_SUCCESS) {
            return srs_error_wrap(err, RTMP_ENCODE_ERROR, "encode flv tag failed");
        }

        out.append(tag);
    }

    return SRS_SUCCESS;
}

srs_error_t SrsFlvTransmuxer::encode_tag(SrsMediaPacket* msg, SrsFrameType type, std::string& out)
{
    out.clear();

    if (!msg) {
        return srs_error_new(NULL_PTR, "media packet is nullptr");
    }

    int size = msg->size();
    if (size < 0 || static_cast<uint32_t>(size) > 0xFFFFFF) {
        return srs_error_new(RTMP_ENCODE_ERROR, "invalid flv payload size:%d", size);
    }
    if (size > 0 && !msg->payload()) {
        return srs_error_new(NULL_PTR, "media payload is nullptr, size:%d", size);
    }

    uint32_t timestamp = msg->_timestamp > 0 ? static_cast<uint32_t>(msg->_timestamp) : 0;

    out.resize(SRS_FLV_TAG_HEADER_SIZE);
    char* header = &out[0];
    header[0] = static_cast<char>(type);
    header[1] = static_cast<char>((size >> 16) & 0xFF);
    header[2] = static_cast<char>((size >> 8) & 0xFF);
    header[3] = static_cast<char>(size & 0xFF);
    header[4] = static_cast<char>((timestamp >> 16) & 0xFF);
    header[5] = static_cast<char>((timestamp >> 8) & 0xFF);
    header[6] = static_cast<char>(timestamp & 0xFF);
    header[7] = static_cast<char>((timestamp >> 24) & 0xFF);
    header[8] = header[9] = header[10] = 0;

    if (size > 0) {
        out.append(msg->payload(), size);
    }

    uint32_t previous_size = SRS_FLV_TAG_HEADER_SIZE + static_cast<uint32_t>(size);
    out.push_back(static_cast<char>((previous_size >> 24) & 0xFF));
    out.push_back(static_cast<char>((previous_size >> 16) & 0xFF));
    out.push_back(static_cast<char>((previous_size >> 8) & 0xFF));
    out.push_back(static_cast<char>(previous_size & 0xFF));

    return SRS_SUCCESS;
}
