#include "platform/coremessaging_proxy/coremessaging_proxy.h"

#include <windows.h>

#include <stdexcept>
#include <string>

namespace
{
    // order must match thunks.asm
    constexpr const char* kNames[] = {
        "CoreUICallComputeMaximumMessageSize",
        "CoreUICallCreateConversationHost",
        "CoreUICallCreateEndpointHost",
        "CoreUICallCreateEndpointHostWithSendPriority",
        "CoreUICallGetAddressOfParameterInBuffer",
        "CoreUICallReceive",
        "CoreUICallSend",
        "CoreUICallSendVaList",
        "CoreUIConfigureTestHost",
        "CoreUIConfigureUserIntegration",
        "CoreUICreate",
        "CoreUICreateAnonymousStream",
        "CoreUICreateEx",
        "CoreUIInitializeTestService",
        "CoreUIOpenExisting",
        "CoreUIRouteToTestRegistrar",
        "CoreUIUninitializeTestService",
        "CreateDispatcherQueueController",
        "CreateDispatcherQueueForCurrentThread",
        "DllCanUnloadNow",
        "DllGetActivationFactory",
        "DllGetClassObject",
        "GetDispatcherQueueForCurrentThread",
        "MsgBlobCreateShared",
        "MsgBlobCreateStack",
        "MsgBufferShare",
        "MsgRelease",
        "MsgStringCreateShared",
        "MsgStringCreateStack",
        "ServiceMain",
        "SvchostPushServiceGlobals",
    };
    constexpr size_t kCount = sizeof(kNames) / sizeof(kNames[0]);
} // namespace

extern "C" FARPROC dp_cm_ptrs[kCount] = {};

namespace dp::platform::coremessaging_proxy
{
    void LoadOriginal()
    {
        wchar_t sys[MAX_PATH];
        const UINT n = GetSystemDirectoryW(sys, MAX_PATH);
        if (n == 0 || n >= MAX_PATH) throw std::runtime_error("GetSystemDirectoryW failed");

        const std::wstring path = std::wstring(sys, n) + L"\\CoreMessaging.dll";
        const HMODULE h = LoadLibraryW(path.c_str());
        if (!h) throw std::runtime_error("Failed to load real CoreMessaging.dll from System32");

        for (size_t i = 0; i < kCount; ++i) dp_cm_ptrs[i] = GetProcAddress(h, kNames[i]);
    }
} // namespace dp::platform::coremessaging_proxy
