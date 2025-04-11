#pragma once

#include "VMProtectSDK.h"

#if VMP
    #define VMP_FUNCTION __declspec(noinline)
    #define VMP_START VMProtectBeginVirtualization(__FUNCTION__);
    #define VMP_VIRTUALIZE VMProtectBeginVirtualization(__FUNCTION__);
    #define VMP_END VMProtectEnd();
#else
    #define VMP_FUNCTION
    #define VMP_START
    #define VMP_VIRTUALIZE
    #define VMP_END
#endif
