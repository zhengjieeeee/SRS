#include "srs_protocol_http-flv_stack.h"

SrsHttpFlvServer::SrsHttpFlvServer(std::shared_ptr<ISrsProtocolWriter> io)
    : _io(io)
    , _encoder(std::make_unique<SrsFlvTransmuxer>())
    , _header_sent(false)
    , _flv_header_sent(false)
{
}

srs_error_t SrsHttpFlvServer::send_header()
{
    srs_error_t err = SRS_SUCCESS;

    if (_header_sent) {
        return err;
    }

    std::string header;
    header.append("HTTP/1.1 200 OK\r\n");
    header.append("Content-Type: video/x-flv\r\n");
    header.append("Cache-Control: no-cache\r\n");
    header.append("Connection: close\r\n");
    header.append("\r\n");

    ssize_t nwrite = 0;
    iovec vec;
    vec.iov_base = header.data();
    vec.iov_len = header.size();
    if ((err = _io->writev(&vec, 1, &nwrite)) != SRS_SUCCESS) {
        return srs_error_wrap(err, WRITE_FAILED, "send http-flv header failed");
    }

    _header_sent = true;

    return err;
}

srs_error_t SrsHttpFlvServer::send_and_free_messages(std::vector<SrsMediaPacket*>& msgs)
{
    srs_error_t err = SRS_SUCCESS;

    if (!_header_sent) {
        err = srs_error_new(STATE_ERROR, "http response header is not sent");
    } else if (!msgs.empty()) {
        std::string data;

        if (!_flv_header_sent) {
            if ((err = _encoder->encode_header(true, true, data)) != SRS_SUCCESS) {
                err = srs_error_wrap(err, RTMP_ENCODE_ERROR, "encode flv header failed");
            }
        }

        std::string tags;
        if (err == SRS_SUCCESS && (err = _encoder->encode_tags(msgs, tags)) == SRS_SUCCESS) {
            data.append(tags);

            iovec vec;
            vec.iov_base = data.data();
            vec.iov_len = data.size();

            ssize_t nwrite = 0;
            if ((err = _io->writev(&vec, 1, &nwrite)) != SRS_SUCCESS) {
                err = srs_error_wrap(err, WRITE_FAILED, "send flv tags failed");
            } else {
                _flv_header_sent = true;
            }
        }
    }

    for (SrsMediaPacket* msg : msgs) {
        delete msg;
    }
    msgs.clear();

    return err;
}
