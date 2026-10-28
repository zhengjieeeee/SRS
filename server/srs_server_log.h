#pragma once

#include "srs_core_log.h"

#define LOG_TRACE_SERVER(fmt, ...) LOG_TRACE("SERVER", fmt, ##__VA_ARGS__)
#define LOG_DEBUG_SERVER(fmt, ...) LOG_DEBUG("SERVER", fmt, ##__VA_ARGS__)
#define LOG_INFO_SERVER(fmt, ...)  LOG_INFO("SERVER", fmt, ##__VA_ARGS__)
#define LOG_WARN_SERVER(fmt, ...)  LOG_WARN("SERVER", fmt, ##__VA_ARGS__)
#define LOG_ERROR_SERVER(fmt, ...) LOG_ERROR("SERVER", fmt, ##__VA_ARGS__)
#define LOG_FATAL_SERVER(fmt, ...) LOG_FATAL("SERVER", fmt, ##__VA_ARGS__)
