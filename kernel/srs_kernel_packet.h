#pragma once

#include <stdint.h>

#include "srs_core_memory.h"
#include "srs_kernel_buffer.h"

enum SrsFrameType
{
    SrsFrameType_Forbidden = 0,

    SrsFrameType_Audio = 8,

    SrsFrameType_Video = 9,

    SrsFrameType_Script = 18,

    SrsFrameType_Command = 20,
};

class SrsMediaPacket
{
public:
    SrsMediaPacket();
    ~SrsMediaPacket();

    SrsMediaPacket(const SrsMediaPacket&) = delete;
    SrsMediaPacket& operator=(const SrsMediaPacket&) = delete;

    SrsMediaPacket* copy();
    
    bool is_av() const;
    bool is_audio() const;
    bool is_video() const;

    char* payload();
    int size();

    void wrap(char* payload, int size);
    bool check(int stream_id);

public:
    SrsFrameType                    _type; 
    int64_t                         _timestamp;  
    SrsSharedPtr<SrsMemoryBlock>    _payload;
    int32_t                         _stream_id;
    int32_t                         _prefer_cid;
};