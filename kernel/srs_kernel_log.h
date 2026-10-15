#pragma once

#include "srs_core_log.h"

#define LOG_TRACE_KERNEL(fmt, ...) LOG_TRACE("Kernel", fmt, ...)
#define LOG_DEBUG_KERNEL(fmt, ...) LOG_DEBUG("Kernel", fmt, ...)
#define LOG_INFO_KERNEL(fmt, ...) LOG_INFO("Kernel", fmt, ...)
#define LOG_WARN_KERNEL(fmt, ...) LOG_WARN("Kernel", fmt, ...)
#define LOG_ERROR_KERNEL(fmt, ...) LOG_ERROR("Kernel", fmt, ...)
#define LOG_FATAL_KERNEL(fmt, ...) LOG_FATAL("Kernel", fmt, ...)