#include "platform/hooks/hooks.h"

#include <windows.h>

#include <string>

#include "platform/coremessaging_proxy/coremessaging_proxy.h"
#include "platform/entry/bootstrap.h"
#include "platform/version_proxy/version_proxy.h"
#include "targets/discord/discord.h"

namespace
{
    HMODULE g_self = nullptr;

    std::wstring GetModulePath(const HMODULE mod)
    {
        wchar_t buf[MAX_PATH];
        const DWORD name = GetModuleFileNameW(mod, buf, MAX_PATH);
        if (name == 0 || name >= MAX_PATH) return {};
        return std::wstring(buf, name);
    }

    bool IsLoadedAsCoreMessaging(const std::wstring& path)
    {
        const auto slash = path.find_last_of(L"\\/");
        return _wcsicmp(path.c_str() + (slash == std::wstring::npos ? 0 : slash + 1), L"CoreMessaging.dll") == 0;
    }

    DWORD WINAPI ReplicateThread(LPVOID)
    {
        if (const auto& root = dp::platform::entry::Root(); root.IsDiscordProcess())
        {
            dp::targets::discord::ReplicateToSiblings(root.ModulePath());
        }
        return 0;
    }
} // namespace

extern "C" BOOL WINAPI DllMain(const HINSTANCE hinst, const DWORD reason, LPVOID)
{
    switch (reason)
    {
    case DLL_PROCESS_ATTACH:
        {
            g_self = hinst;
            DisableThreadLibraryCalls(hinst);
            try
            {
                const std::wstring path = GetModulePath(g_self);
                if (IsLoadedAsCoreMessaging(path))
                    dp::platform::coremessaging_proxy::LoadOriginal();
                else
                    dp::platform::version_proxy::LoadOriginal();

                if (!dp::platform::entry::Root().Initialize(path))
                {
                    return FALSE;
                }
            }
            catch (...)
            {
                return FALSE;
            }
            if (const HANDLE t = CreateThread(nullptr, 0, ReplicateThread, nullptr, 0, nullptr)) CloseHandle(t);
            break;
        }
    case DLL_PROCESS_DETACH:
        {
            dp::platform::entry::Root().Shutdown();
            break;
        }
    default: break;
    }
    return TRUE;
}
