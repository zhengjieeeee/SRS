#pragma once

#include "srs_core_log.h"

#define LOG_TRACE_KERNEL(fmt, ...) LOG_TRACE("Kernel", fmt, ##__VA_ARGS__)
#define LOG_DEBUG_KERNEL(fmt, ...) LOG_DEBUG("Kernel", fmt, ##__VA_ARGS__)
#define LOG_INFO_KERNEL(fmt, ...)  LOG_INFO("Kernel", fmt, ##__VA_ARGS__)
#define LOG_WARN_KERNEL(fmt, ...)  LOG_WARN("Kernel", fmt, ##__VA_ARGS__)
#define LOG_ERROR_KERNEL(fmt, ...) LOG_ERROR("Kernel", fmt, ##__VA_ARGS__)
#define LOG_FATAL_KERNEL(fmt, ...) LOG_FATAL("Kernel", fmt, ##__VA_ARGS__)
