#include "targets/discord/discord.h"

#include <algorithm>
#include <windows.h>
#include <array>

#include "infrastructure/logging/log.h"

namespace dp::targets::discord
{
    namespace
    {
        constexpr std::array<const wchar_t*, 3> kDiscordExeNames = {
            L"Discord.exe",
            L"DiscordPTB.exe",
            L"DiscordCanary.exe",
        };

        constexpr std::array<const wchar_t*, 2> kDirPrefixes = {
            L"app-",
            L"phoenix-",
        };

        constexpr std::array<const wchar_t*, 2> kReplicatedFiles = {
            L"discord-proxy.ini",
            L"discord-proxy-packet.bin", // optional
        };

        bool IEquals(const std::wstring& a, const std::wstring& b)
        {
            return a.size() == b.size() && _wcsicmp(a.c_str(), b.c_str()) == 0;
        }

        std::wstring TrimTrailingSlash(const std::wstring& s)
        {
            if (!s.empty() && (s.back() == L'\\' || s.back() == L'/')) return s.substr(0, s.size() - 1);
            return s;
        }

        std::wstring WithSlash(std::wstring s)
        {
            if (!s.empty() && s.back() != L'\\' && s.back() != L'/') s.push_back(L'\\');
            return s;
        }
    } // namespace

    bool IsDiscordExecutable(const std::wstring& filename)
    {
        for (auto* name : kDiscordExeNames)
        {
            if (IEquals(filename, name)) return true;
        }
        return false;
    }

    bool DirHasDiscordExecutable(const std::wstring& dir)
    {
        const std::wstring base = WithSlash(dir);
        for (auto* name : kDiscordExeNames)
        {
            if (GetFileAttributesW((base + name).c_str()) != INVALID_FILE_ATTRIBUTES) return true;
        }
        return false;
    }

    bool IsPhoenixDir(const std::wstring& dir)
    {
        const std::wstring trimmed = TrimTrailingSlash(dir);
        const size_t slash = trimmed.find_last_of(L"\\/");
        const std::wstring leaf = slash == std::wstring::npos ? trimmed : trimmed.substr(slash + 1);
        if (_wcsnicmp(leaf.c_str(), L"phoenix-", 8) == 0) return true;
        return GetFileAttributesW((WithSlash(dir) + L"discord_media_core.dll").c_str()) != INVALID_FILE_ATTRIBUTES;
    }

    std::vector<std::wstring> FindSiblingAppDirs(const std::wstring& moduleDir)
    {
        std::vector<std::wstring> result;

        const std::wstring trimmed = TrimTrailingSlash(moduleDir);
        const size_t slash = trimmed.find_last_of(L"\\/");
        if (slash == std::wstring::npos) return result;
        const std::wstring parent = trimmed.substr(0, slash);

        for (auto* prefix : kDirPrefixes)
        {
            const std::wstring search = parent + L"\\" + prefix + L"*";
            WIN32_FIND_DATAW fd{};
            const HANDLE h = FindFirstFileW(search.c_str(), &fd);
            if (h == INVALID_HANDLE_VALUE) continue;
            do
            {
                if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
                std::wstring full = parent + L"\\" + fd.cFileName + L"\\";
                if (DirHasDiscordExecutable(full)) result.push_back(full);
            }
            while (FindNextFileW(h, &fd));
            FindClose(h);
        }
        return result;
    }

    void ReplicateToSiblings(const std::wstring& modulePath)
    {
        const size_t slash = modulePath.find_last_of(L"\\/");
        if (slash == std::wstring::npos) return;
        const std::wstring src = modulePath.substr(0, slash + 1);

        // the installer's client checkboxes, everything is allowed by default
        const std::wstring ini = src + L"discord-proxy.ini";
        const bool toApp = GetPrivateProfileIntW(L"replicate", L"app", 1, ini.c_str()) != 0;
        const bool toPhoenix = GetPrivateProfileIntW(L"replicate", L"phoenix", 1, ini.c_str()) != 0;

        for (const auto& dst : FindSiblingAppDirs(src))
        {
            if (!(IsPhoenixDir(dst) ? toPhoenix : toApp)) continue;

            // the DLL name depends on the target client, not on ours
            const std::wstring dstDll = dst + (IsPhoenixDir(dst) ? L"CoreMessaging.dll" : L"version.dll");
            if (GetFileAttributesW(dstDll.c_str()) != INVALID_FILE_ATTRIBUTES) continue;

            CopyFileW(modulePath.c_str(), dstDll.c_str(), TRUE);
            for (auto* file : kReplicatedFiles)
            {
                std::wstring s = src + file;
                if (GetFileAttributesW(s.c_str()) == INVALID_FILE_ATTRIBUTES) continue;
                std::wstring d = dst + file;
                CopyFileW(s.c_str(), d.c_str(), FALSE);
            }
        }
    }
} // namespace dp::targets::discord
