#pragma once

#include "../../include/openxr/openxr.h"
#include "../../include/openxr/openxr_platform.h"

#ifdef OPENLINKVR_EXPORTS
#define OPENLINKVR_API __declspec(dllexport)
#else
#define OPENLINKVR_API __declspec(dllimport)
#endif

extern "C" {
    OPENLINKVR_API XrResult xrGetInstanceProcAddr(
        XrInstance instance,
        const char* name,
        PFN_xrVoidFunction* function);

    OPENLINKVR_API XrResult xrCreateInstance(
        const XrInstanceCreateInfo* createInfo,
        XrInstance* instance);

    OPENLINKVR_API XrResult xrDestroyInstance(
        XrInstance instance);

    OPENLINKVR_API XrResult xrGetInstanceProperties(
        XrInstance instance,
        XrInstanceProperties* instanceProperties);
}
