#include <cstdio>
#include <cstring>

#include "srs_core_log.h"
#include "srs_kernel_error.h"

// The global logger is declared extern in srs_core_log.h, define it here.
SrsUniquePtr<SrsLog> _global_logger(new SrsLog());

static int s_pass = 0;
static int s_fail = 0;

#define CHECK_TRUE(cond)                                                          \
    do {                                                                          \
        if (cond) {                                                               \
            s_pass++;                                                             \
            printf("  PASS: %s\n", #cond);                                        \
        } else {                                                                  \
            s_fail++;                                                             \
            printf("  FAIL: %s (%s:%d)\n", #cond, __FILE__, __LINE__);            \
        }                                                                         \
    } while (0)

// Simulate a low-level io failure, like SrsStSocket::read.
static srs_error_t do_socket_read(int fd)
{
    return srs_error_new(1007, 1, "socket read failed, fd=%d", fd);
}

// Simulate a middle layer, like SrsRtmpServer::recv_message.
static srs_error_t do_recv_message(int fd)
{
    srs_error_t err = do_socket_read(fd);
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, 2007, 1, "rtmp: recv message");
    }
    return err;
}

// Simulate the top service, like SrsRtmpConn::service.
static srs_error_t do_service(int fd)
{
    srs_error_t err = do_recv_message(fd);
    if (err != SRS_SUCCESS) {
        return srs_error_wrap(err, 2010, 1, "rtmp: stream service");
    }
    return err;
}

static void test_log_levels()
{
    printf("== test_log_levels: expect 6 lines on console ==\n");
    LOG_TRACE("test", "trace message, int=%d", 1);
    LOG_DEBUG("test", "debug message, str=%s", "hello");
    LOG_INFO("test", "info message");
    LOG_WARN("test", "warn message, float=%.2f", 3.14);
    LOG_ERROR("test", "error message");
    LOG_FATAL("test", "fatal message");
    CHECK_TRUE(true);
}

static void test_single_error()
{
    printf("== test_single_error ==\n");
    srs_error_t err = srs_error_new(1007, 1, "socket read failed, fd=%d", 5);

    CHECK_TRUE(err != SRS_SUCCESS);
    CHECK_TRUE(SrsError::error_code(err) == 1007);

    std::string d = SrsError::desc(err);
    CHECK_TRUE(d.find("socket read failed, fd=5") != std::string::npos);
    CHECK_TRUE(d.find("srs_unit_core_test.cpp") != std::string::npos);
    CHECK_TRUE(d.find("errno=1007") != std::string::npos);

    LOG_ERROR("test", "single error via log: %s", d.c_str());

    srs_error_free(err);
    CHECK_TRUE(err == SRS_SUCCESS);
}

static void test_chained_error()
{
    printf("== test_chained_error ==\n");
    srs_error_t err = do_service(5);

    CHECK_TRUE(err != SRS_SUCCESS);
    // With explicit code in wrap, the code comes from the outermost wrap.
    CHECK_TRUE(SrsError::error_code(err) == 2010);

    // desc only shows the top level.
    std::string top = SrsError::desc(err);
    CHECK_TRUE(top.find("rtmp: stream service") != std::string::npos);
    CHECK_TRUE(top.find("socket read failed") == std::string::npos);

    // desc_all walks the whole chain, outermost first, each level keeps its own code.
    std::string all = SrsError::desc_all(err);
    size_t p_service = all.find("rtmp: stream service");
    size_t p_recv = all.find("rtmp: recv message");
    size_t p_socket = all.find("socket read failed, fd=5");
    CHECK_TRUE(p_service != std::string::npos);
    CHECK_TRUE(p_recv != std::string::npos);
    CHECK_TRUE(p_socket != std::string::npos);
    CHECK_TRUE(p_service < p_recv && p_recv < p_socket);
    CHECK_TRUE(all.find("errno=2010") != std::string::npos);
    CHECK_TRUE(all.find("errno=2007") != std::string::npos);
    CHECK_TRUE(all.find("errno=1007") != std::string::npos);

    LOG_ERROR("test", "chained error via log:\n%s", all.c_str());

    srs_error_free(err);
    CHECK_TRUE(err == SRS_SUCCESS);
}

static void test_success_error()
{
    printf("== test_success_error ==\n");
    srs_error_t err = SRS_SUCCESS;

    CHECK_TRUE(SrsError::error_code(err) == 0);
    CHECK_TRUE(SrsError::desc(err) == "success");
    CHECK_TRUE(SrsError::desc_all(err) == "success");

    // Freeing a success (nullptr) is a no-op and must be safe.
    srs_error_free(err);
    CHECK_TRUE(err == SRS_SUCCESS);
}

int main()
{
    test_log_levels();
    test_single_error();
    test_chained_error();
    test_success_error();

    printf("\n==== result: %d passed, %d failed ====\n", s_pass, s_fail);
    return s_fail == 0 ? 0 : 1;
}
