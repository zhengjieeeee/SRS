#include "srs_kernel_packet.h"

SrsMediaPacket::SrsMediaPacket()
    : _type(SrsFrameType_Forbidden)
    , _timestamp(0)
    , _payload(nullptr)
    , _stream_id(0)
    , _prefer_cid(0)
{
}

SrsMediaPacket::~SrsMediaPacket()
{
}

SrsMediaPacket* SrsMediaPacket::copy()
{
    SrsMediaPacket* cp = new SrsMediaPacket();

    cp->_type       = _type;
    cp->_timestamp  = _timestamp;
    cp->_payload    = _payload;
    cp->_stream_id  = _stream_id;
    cp->_prefer_cid = _prefer_cid;

    return cp;
}

bool SrsMediaPacket::is_av() const
{
    return _type == SrsFrameType_Audio || _type == SrsFrameType_Video;
}

bool SrsMediaPacket::is_audio() const
{
    return _type == SrsFrameType_Audio;
}

bool SrsMediaPacket::is_video() const
{
    return _type == SrsFrameType_Video;
}

char* SrsMediaPacket::payload()
{
    return _payload.get() ? _payload->data() : nullptr;
}

int SrsMediaPacket::size()
{
    return _payload.get() ? (int)_payload->size() : 0;
}

void SrsMediaPacket::wrap(char* payload, int size)
{
    _payload = SrsSharedPtr<SrsMemoryBlock>(new SrsMemoryBlock(payload, size));
}

bool SrsMediaPacket::check(int stream_id)
{
    if (_stream_id == 0) {
        _stream_id = stream_id;
    }

    return _stream_id == stream_id;
}
