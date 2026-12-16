#pragma once

#include "srs_kernel_resource.h"
#include "srs_kernel_st.h"

class ISrsConn : public ISrsResource, public ISrsCoroutineHandler
{
public:
    virtual ~ISrsConn() = default;

    virtual srs_error_t start() = 0;
};
