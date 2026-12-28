#include <iostream>

#include "core/srs_core_config.h"
#include "server/srs_server.h"
#include "3rdparty/St_Coroutine/inc/st_scheduler.h"

int main(int argc, char **argv)
{
    if (argc != 2) {
        std::cout << "\033[31m[Main][ERROR] Usage: " << argv[0] << " <config_file>\033[0m" << std::endl;
        return 1;
    }

    std::string config_file = argv[1];

    St_Coroutine::Scheduler sched;
    if (!sched.init()) {
        std::cerr << "\033[31m[Main][ERROR] Failed to initialize coroutine scheduler\033[0m" << std::endl;
        return 1;
    }

    std::shared_ptr<SrsServer> server = std::make_shared<SrsServer>();
    srs_error_t err = server->init(config_file);
    if (err != SRS_SUCCESS) {
        std::cerr << "\033[31m[Main][ERROR] Failed to initialize server, path: " << config_file << ", error: \033[0m" << SrsError::desc_all(err) << std::endl;
        return 1;
    }

    err = server->run();
    if (err != SRS_SUCCESS) {
        std::cerr << "\033[31m[Main][ERROR] Failed to run server, path: " << config_file << ", error: " << SrsError::desc_all(err) << "\033[0m" << std::endl;
        return 1;
    }

    sched.run();

    std::cout << "[Main][INFO] Server exit" << std::endl;

    return 0;
}