#pragma once

#include "srs_core_log.h"

#define LOG_TRACE_PROTOCOL(fmt, ...) LOG_TRACE("PROTOCOL", fmt, ##__VA_ARGS__)
#define LOG_DEBUG_PROTOCOL(fmt, ...) LOG_DEBUG("PROTOCOL", fmt, ##__VA_ARGS__)
#define LOG_INFO_PROTOCOL(fmt, ...)  LOG_INFO("PROTOCOL", fmt, ##__VA_ARGS__)
#define LOG_WARN_PROTOCOL(fmt, ...)  LOG_WARN("PROTOCOL", fmt, ##__VA_ARGS__)
#define LOG_ERROR_PROTOCOL(fmt, ...) LOG_ERROR("PROTOCOL", fmt, ##__VA_ARGS__)
#define LOG_FATAL_PROTOCOL(fmt, ...) LOG_FATAL("PROTOCOL", fmt, ##__VA_ARGS__)