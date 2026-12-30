#include "srs_kernel_file.h"

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

SrsFileWriter::SrsFileWriter()
    : _fd(-1)
    , _is_open(false)
{
}

SrsFileWriter::~SrsFileWriter()
{
    close();
}

srs_error_t SrsFileWriter::open(const std::string& path)
{
    if (path.empty()) {
        return srs_error_new(PARSE_FAILED, "file path is empty");
    }
    if (is_open()) {
        return srs_error_new(STATE_ERROR, "file is already open, path:%s", _file_path.c_str());
    }

    int fd = ::open(path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        return srs_error_new(OPEN_FAILED, "open file failed, path:%s, error:%s", path.c_str(), strerror(errno));
    }

    _file_path = path;
    _fd = fd;
    _is_open = true;

    return SRS_SUCCESS;
}

void SrsFileWriter::close()
{
    if (_fd >= 0) {
        ::close(_fd);
    }

    _fd = -1;
    _is_open = false;
}

bool SrsFileWriter::is_open()
{
    return _is_open && _fd >= 0;
}

int64_t SrsFileWriter::tellg()
{
    if (!is_open()) {
        return -1;
    }

    return static_cast<int64_t>(::lseek(_fd, 0, SEEK_CUR));
}

int64_t SrsFileWriter::file_size()
{
    if (!is_open()) {
        return -1;
    }

    struct stat st;
    if (::fstat(_fd, &st) != 0) {
        return -1;
    }

    return static_cast<int64_t>(st.st_size);
}

srs_error_t SrsFileWriter::lseek(off_t offset, int whence, off_t* seeked)
{
    if (!is_open()) {
        return srs_error_new(STATE_ERROR, "file is not open");
    }

    off_t pos = ::lseek(_fd, offset, whence);
    if (pos < 0) {
        return srs_error_new(LSEEK_FAILED,
                             "seek file failed, path:%s, offset:%ld, whence:%d, error:%s",
                             _file_path.c_str(), static_cast<long>(offset), whence, strerror(errno));
    }

    if (seeked) {
        *seeked = pos;
    }

    return SRS_SUCCESS;
}

srs_error_t SrsFileWriter::write(void* buf, size_t size, ssize_t* nwrite)
{
    if (nwrite) {
        *nwrite = 0;
    }
    if (!is_open()) {
        return srs_error_new(STATE_ERROR, "file is not open");
    }
    if (!buf && size > 0) {
        return srs_error_new(NULL_PTR, "write buffer is nullptr, size:%zu", size);
    }
    if (size == 0) {
        return SRS_SUCCESS;
    }

    ssize_t n = 0;
    do {
        n = ::write(_fd, buf, size);
    } while (n < 0 && errno == EINTR);

    if (n < 0) {
        return srs_error_new(WRITE_FAILED, "write file failed, path:%s, error:%s", _file_path.c_str(), strerror(errno));
    }
    if (n == 0) {
        return srs_error_new(WRITE_FAILED, "write zero bytes, path:%s, size:%zu", _file_path.c_str(), size);
    }

    if (nwrite) {
        *nwrite = n;
    }

    return SRS_SUCCESS;
}

srs_error_t SrsFileWriter::write_fully(void* buf, size_t size, ssize_t* nwrite)
{
    ssize_t total = 0;
    if (nwrite) {
        *nwrite = 0;
    }

    char* data = static_cast<char*>(buf);
    while (total < static_cast<ssize_t>(size)) {
        ssize_t n = 0;
        srs_error_t err = write(data + total, size - total, &n);
        if (err != SRS_SUCCESS) {
            if (nwrite) {
                *nwrite = total;
            }
            return err;
        }

        total += n;
        if (nwrite) {
            *nwrite = total;
        }
    }

    return SRS_SUCCESS;
}

srs_error_t SrsFileWriter::writev(iovec* vec, size_t cnt, ssize_t* nwrite)
{
    if (!vec && cnt > 0) {
        return srs_error_new(NULL_PTR, "iovec is nullptr, cnt:%zu", cnt);
    }

    ssize_t total = 0;
    if (nwrite) {
        *nwrite = 0;
    }

    for (size_t i = 0; i < cnt; ++i) {
        ssize_t n = 0;
        srs_error_t err = write_fully(vec[i].iov_base, vec[i].iov_len, &n);
        total += n;
        if (nwrite) {
            *nwrite = total;
        }
        if (err != SRS_SUCCESS) {
            return err;
        }
    }

    return SRS_SUCCESS;
}
