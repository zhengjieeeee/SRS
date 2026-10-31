#include <time.h>

#include "srs_core_ulit.h"
#include "srs_protocol_rtmp_stack.h"

constexpr int SRS_RTMP_C0C1_SIZE   = 1537;
constexpr int SRS_RTMP_S0S1S2_SIZE = 3073;
constexpr int SRS_RTMP2_SIZE     = 1536;

srs_error_t SrsRtmpHandshakeBytes::read_c0c1(std::shared_ptr<ISrsProtocolReadWriter> io)
{
    srs_error_t err = SRS_SUCCESS;

    if (_c0c1) {
        return srs_error_new(VALID_PTR, "", "SrsRtmpHandshakeBytes _c0c1 is not null");
    }

    _c0c1 = new char[SRS_RTMP_C0C1_SIZE];
    ssize_t n = 0;
    err = io->read_fully(_c0c1, SRS_RTMP_C0C1_SIZE, &n);
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, READ_FULLY_FAILED, "", "SrsRtmpHandshakeBytes read_c0c1 read fully failed");
    }

    if (n != SRS_RTMP_C0C1_SIZE) {
        return srs_error_new(READ_FULLY_FAILED, "", "SrsRtmpHandshakeBytes read_c0c1 read fully is not fully, n:%d", n);
    }

    if (_c0c1[0] != 0x03) {
        return srs_error_new(RTMP_VERSION_ERROR, "", "SrsRtmpHandshakeBytes read_c0c1 version error, version:%hhu", _c0c1[0]);
    }

    return err;
}

srs_error_t SrsRtmpHandshakeBytes::read_s0s1s2(std::shared_ptr<ISrsProtocolReadWriter> io)
{

}

srs_error_t SrsRtmpHandshakeBytes::read_c2(std::shared_ptr<ISrsProtocolReadWriter> io)
{

}

srs_error_t SrsRtmpHandshakeBytes::create_c0c1()
{

}

srs_error_t SrsRtmpHandshakeBytes::create_s0s1s2(const char* c1)
{
    srs_error_t err = SRS_SUCCESS;

    if (_s0s1s2) {
        return srs_error_new(VALID_PTR, "", "SrsRtmpHandshakeBytes create_s0s1s2 _s0s1s2 is not null");
    }

    if (!_c0c1) {
        return srs_error_new(NULL_PTR, "", "SrsRtmpHandshakeBytes create_s0s1s2 _c0c1 is nullptr");
    }

    _s0s1s2 = new char[SRS_RTMP_S0S1S2_SIZE];
    generate_random_bytes(_s0s1s2, SRS_RTMP_S0S1S2_SIZE);

    SrsBuffer stream(_s0s1s2, SRS_RTMP_S0S1S2_SIZE);
    stream.write_1bytes(0x03);
    stream.write_4bytes(((int32_t) ::time(NULL)));
    stream.append(_c0c1 + 1, 4);

    memcpy(_s0s1s2 + SRS_RTMP_C0C1_SIZE, _c0c1, SRS_RTMP_C0C1_SIZE - 1);

    return err;
}

srs_error_t SrsRtmpHandshakeBytes::create_c2()
{

}

void SrsRtmpHandshakeBytes::dispose()
{
    
}