#include "install.h"

#include <windows.h>
#include <shlobj.h>
#include <tlhelp32.h>

#include <algorithm>
#include <array>
#include <sstream>

#include "resource.h"

namespace dpi
{
    namespace
    {
        constexpr std::array<const wchar_t*, 3> kVariants = {
            L"Discord", L"DiscordPTB", L"DiscordCanary",
        };

        constexpr std::array<const wchar_t*, 3> kExeNames = {
            L"Discord.exe", L"DiscordPTB.exe", L"DiscordCanary.exe",
        };

        std::wstring GetLocalAppData()
        {
            wchar_t buf[MAX_PATH];
            if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, buf))) return L"";
            return buf;
        }

        bool FileExists(const std::wstring& p)
        {
            DWORD a = GetFileAttributesW(p.c_str());
            return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
        }

        bool DirExists(const std::wstring& p)
        {
            DWORD a = GetFileAttributesW(p.c_str());
            return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
        }

        bool DirHasAnyDiscordExe(const std::wstring& dir)
        {
            for (auto* exe : kExeNames)
            {
                if (FileExists(dir + L"\\" + exe)) return true;
            }
            return false;
        }

        constexpr std::array<const wchar_t*, 2> kDirPrefixes = {
            L"app-", L"phoenix-",
        };

        std::wstring LeafName(const std::wstring& p)
        {
            const auto slash = p.find_last_of(L"\\/");
            return slash == std::wstring::npos ? p : p.substr(slash + 1);
        }

        std::wstring ParentDir(const std::wstring& p)
        {
            const auto slash = p.find_last_of(L"\\/");
            return slash == std::wstring::npos ? L"" : p.substr(0, slash);
        }

        bool HasPrefix(const std::wstring& s, const wchar_t* prefix)
        {
            return _wcsnicmp(s.c_str(), prefix, wcslen(prefix)) == 0;
        }

        bool IsPhoenixDir(const std::wstring& dir)
        {
            return HasPrefix(LeafName(dir), L"phoenix-") || FileExists(dir + L"\\discord_media_core.dll");
        }

        // client of the same channel as dir, ignoring the app-/phoenix- kind
        Client ChannelOf(const std::wstring& dir)
        {
            if (FileExists(dir + L"\\DiscordPTB.exe")) return kPtb;
            if (FileExists(dir + L"\\DiscordCanary.exe")) return kCanary;
            return kStable;
        }

        Client ClientOf(const std::wstring& dir)
        {
            return IsPhoenixDir(dir) ? kPhoenix : ChannelOf(dir);
        }

        // returns true if something was deleted
        bool RemoveFiles(const std::wstring& dir, int& failed)
        {
            constexpr std::array<const wchar_t*, 4> kFiles = {
                L"version.dll", L"CoreMessaging.dll", L"discord-proxy.ini", L"discord-proxy-packet.bin",
            };
            bool any = false;
            for (auto* f : kFiles)
            {
                const std::wstring p = dir + L"\\" + f;
                if (!FileExists(p)) continue;
                if (DeleteFileW(p.c_str())) any = true;
                else ++failed;
            }
            return any;
        }

        std::wstring ReadUserString(const std::wstring& key, const wchar_t* value)
        {
            wchar_t buf[1024]{};
            DWORD size = sizeof(buf);
            if (RegGetValueW(HKEY_CURRENT_USER, key.c_str(), value, RRF_RT_REG_SZ, nullptr, buf, &size) != ERROR_SUCCESS)
                return L"";
            return buf;
        }

        void AddBaseDir(std::wstring dir, std::vector<std::wstring>& out)
        {
            while (!dir.empty() && (dir.back() == L'\\' || dir.back() == L'/')) dir.pop_back();
            if (dir.empty() || !DirExists(dir)) return;
            const bool known = std::any_of(out.begin(), out.end(), [&](const std::wstring& d)
            {
                return _wcsicmp(d.c_str(), dir.c_str()) == 0;
            });
            if (!known) out.push_back(dir);
        }

        // folders that contain app-* / phoenix-*
        std::vector<std::wstring> FindBaseDirs()
        {
            std::vector<std::wstring> out;

            constexpr std::array<const wchar_t*, 4> kUninstallNames = {
                L"Discord", L"DiscordPTB", L"DiscordCanary", L"DiscordPhoenix",
            };
            for (auto* name : kUninstallNames)
            {
                const std::wstring key =
                    std::wstring(L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\") + name;
                AddBaseDir(ReadUserString(key, L"InstallLocation"), out);
            }

            // discord:// handler: "<base>\app-x\Discord.exe" --url -- "%1"
            const std::wstring cmd = ReadUserString(L"Software\\Classes\\Discord\\shell\\open\\command", nullptr);
            if (cmd.size() > 1 && cmd.front() == L'"')
            {
                if (const auto end = cmd.find(L'"', 1); end != std::wstring::npos)
                {
                    const std::wstring exe = cmd.substr(1, end - 1);
                    const bool isDiscord = std::any_of(kExeNames.begin(), kExeNames.end(), [&](const wchar_t* n)
                    {
                        return _wcsicmp(LeafName(exe).c_str(), n) == 0;
                    });
                    std::wstring dir = ParentDir(exe);
                    for (auto* prefix : kDirPrefixes)
                    {
                        if (HasPrefix(LeafName(dir), prefix))
                        {
                            dir = ParentDir(dir);
                            break;
                        }
                    }
                    if (isDiscord) AddBaseDir(dir, out);
                }
            }

            if (const auto la = GetLocalAppData(); !la.empty())
            {
                for (auto* v : kVariants) AddBaseDir(la + L"\\" + v, out);
            }
            return out;
        }

        void EnumerateAppDirs(const std::wstring& base, const wchar_t* prefix, std::vector<std::wstring>& out)
        {
            const std::wstring search = base + L"\\" + prefix + L"*";
            WIN32_FIND_DATAW fd{};
            const HANDLE h = FindFirstFileW(search.c_str(), &fd);
            if (h == INVALID_HANDLE_VALUE) return;
            do
            {
                if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
                std::wstring name = fd.cFileName;
                if (name == L"." || name == L"..") continue;
                if (std::wstring full = base + L"\\" + name; DirHasAnyDiscordExe(full)) out.push_back(full);
            }
            while (FindNextFileW(h, &fd));
            FindClose(h);
        }

        bool WriteAllBytes(const std::wstring& path, const void* data, const DWORD size)
        {
            const HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
                                         CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (h == INVALID_HANDLE_VALUE) return false;
            DWORD written = 0;
            const bool ok = WriteFile(h, data, size, &written, nullptr) && written == size;
            CloseHandle(h);
            return ok;
        }

        bool ExtractRcData(const int resId, const std::wstring& dst)
        {
            const HRSRC hres = FindResourceW(nullptr, MAKEINTRESOURCEW(resId), RT_RCDATA);
            if (!hres) return false;
            const DWORD size = SizeofResource(nullptr, hres);
            const HGLOBAL hg = LoadResource(nullptr, hres);
            if (!hg || size == 0) return false;
            const void* data = LockResource(hg);
            if (!data) return false;
            return WriteAllBytes(dst, data, size);
        }

        bool ExtractEmbeddedDll(const std::wstring& dst)
        {
            return ExtractRcData(IDR_VERSION_DLL, dst);
        }

        int PacketResId(PacketPreset p)
        {
            switch (p)
            {
            case PacketPreset::GoogleQuic: return IDR_PACKET_GOOGLE;
            case PacketPreset::DbankQuic: return IDR_PACKET_DBANK;
            case PacketPreset::Stun: return IDR_PACKET_STUN;
            default: return 0;
            }
        }

        bool WritePacketPreset(const std::wstring& dst, const PacketPreset p)
        {
            const int id = PacketResId(p);
            if (id == 0) return true;
            return ExtractRcData(id, dst);
        }

        std::string MakeIniContent(const Settings& s, const Client channel)
        {
            std::ostringstream o;
            o << "; autogenerated\r\n";
            o << "[proxy]\r\n";
            o << "url = " << s.proxyUrl << "\r\n\r\n";
            o << "[udp]\r\n";
            o << "mode = " << s.udpMode << "\r\n";
            o << "packet_file = discord-proxy-packet.bin\r\n";
            o << "resend_interval_sec = " << s.resendIntervalSec << "\r\n\r\n";
            // which folders the DLL may copy itself into after a Discord update
            o << "[replicate]\r\n";
            o << "app = " << ((s.clients & channel) ? 1 : 0) << "\r\n";
            o << "phoenix = " << ((s.clients & kPhoenix) ? 1 : 0) << "\r\n\r\n";
            // only the installer reads this, to restore its own choice
            o << "[installer]\r\n";
            o << "packet = " << static_cast<int>(s.packet) << "\r\n\r\n";
            o << "[log]\r\n";
            if (s.verboseLog)
            {
                o << "level = debug\r\n";
                o << "file = discord-proxy.log\r\n";
            }
            else
            {
                o << "level = error\r\n";
                o << "file =\r\n";
            }
            return o.str();
        }

        bool WriteIni(const std::wstring& dst, const Settings& s, const Client channel)
        {
            const std::string content = MakeIniContent(s, channel);
            return WriteAllBytes(dst, content.data(), static_cast<DWORD>(content.size()));
        }
    } // namespace

    std::vector<std::wstring> DetectAppDirs()
    {
        std::vector<std::wstring> out;
        for (const auto& base : FindBaseDirs())
        {
            for (auto* prefix : kDirPrefixes) EnumerateAppDirs(base, prefix, out);
        }
        return out;
    }

    namespace
    {
        constexpr const wchar_t* kIniName = L"\\discord-proxy.ini";

        std::wstring InstallerDir()
        {
            wchar_t path[MAX_PATH];
            const DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
            if (n == 0 || n >= MAX_PATH) return L"";
            return ParentDir(std::wstring(path, n));
        }

        std::string Trim(const std::string& s)
        {
            const auto a = s.find_first_not_of(" \t\r\n");
            if (a == std::string::npos) return "";
            return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
        }

        // the file is UTF-8, so GetPrivateProfileString would garble non-ASCII passwords
        bool ParseIni(const std::wstring& path, Settings& s)
        {
            const HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                                            FILE_ATTRIBUTE_NORMAL, nullptr);
            if (file == INVALID_HANDLE_VALUE) return false;
            char buf[8192];
            DWORD read = 0;
            const BOOL ok = ReadFile(file, buf, sizeof(buf), &read, nullptr);
            CloseHandle(file);
            if (!ok) return false;

            std::istringstream in(std::string(buf, read));
            std::string line, section;
            bool hasProxy = false;
            while (std::getline(in, line))
            {
                line = Trim(line);
                if (line.empty() || line.front() == ';') continue;
                if (line.front() == '[')
                {
                    section = line;
                    continue;
                }
                const auto eq = line.find('=');
                if (eq == std::string::npos) continue;
                const std::string key = Trim(line.substr(0, eq));
                const std::string value = Trim(line.substr(eq + 1));

                if (section == "[proxy]" && key == "url")
                {
                    s.proxyUrl = value;
                    hasProxy = true;
                }
                else if (section == "[udp]" && key == "mode") s.udpMode = value;
                else if (section == "[udp]" && key == "resend_interval_sec")
                    s.resendIntervalSec = static_cast<uint32_t>(strtoul(value.c_str(), nullptr, 10));
                else if (section == "[installer]" && key == "packet")
                {
                    const int n = atoi(value.c_str());
                    if (n >= 0 && n <= static_cast<int>(PacketPreset::Stun)) s.packet = static_cast<PacketPreset>(n);
                }
                else if (section == "[log]" && key == "level") s.verboseLog = value == "debug";
            }
            return hasProxy;
        }
    } // namespace

    bool LoadSettings(Settings& out)
    {
        // the copy next to the installer is the latest one and survives Uninstall
        std::vector<std::wstring> dirs = {InstallerDir()};
        for (auto& d : DetectAppDirs()) dirs.push_back(d);
        for (const auto& d : dirs)
        {
            Settings s = out;
            if (ParseIni(d + kIniName, s))
            {
                out = s;
                return true;
            }
        }
        return false;
    }

    ClientState DetectClients()
    {
        ClientState state;
        for (const auto& d : DetectAppDirs())
        {
            const Client client = ClientOf(d);
            state.found |= client;
            if (FileExists(d + L"\\discord-proxy.ini")) state.installed |= client;
        }
        return state;
    }

    InstallResult Install(const Settings& s)
    {
        InstallResult r;
        const auto dirs = DetectAppDirs();
        if (dirs.empty())
        {
            r.summary = L"No Discord installations found in %LocalAppData%";
            return r;
        }
        // remember for the next launch, a read-only folder is not an error
        const std::string saved = MakeIniContent(s, kStable);
        WriteAllBytes(InstallerDir() + kIniName, saved.data(), static_cast<DWORD>(saved.size()));

        int removed = 0;
        for (const auto& d : dirs)
        {
            if (!(s.clients & ClientOf(d)))
            {
                if (RemoveFiles(d, r.failed)) ++removed;
                continue;
            }

            std::wstring dll = d + (IsPhoenixDir(d) ? L"\\CoreMessaging.dll" : L"\\version.dll");
            std::wstring ini = d + L"\\discord-proxy.ini";
            std::wstring packet = d + L"\\discord-proxy-packet.bin";

            bool ok = ExtractEmbeddedDll(dll) && WriteIni(ini, s, ChannelOf(d));
            if (ok && s.packet != PacketPreset::Builtin)
            {
                ok = WritePacketPreset(packet, s.packet);
            }
            else if (ok && s.packet == PacketPreset::Builtin)
            {
                if (FileExists(packet)) DeleteFileW(packet.c_str());
            }
            if (ok) ++r.touched;
            else ++r.failed;
        }
        std::wostringstream ss;
        ss << L"Installed into " << r.touched << L" folders";
        if (removed) ss << L", removed from " << removed;
        if (r.failed) ss << L"; " << r.failed << L" failed, close Discord if running";
        else ss << L" Restart Discord to apply";
        r.summary = ss.str();
        return r;
    }

    std::vector<RunningProc> FindRunningDiscord()
    {
        constexpr std::array<const wchar_t*, 4> kProcNames = {
            L"Discord.exe", L"DiscordPTB.exe", L"DiscordCanary.exe", L"Update.exe",
        };

        std::vector<RunningProc> out;
        const HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return out;

        PROCESSENTRY32W pe{};
        pe.dwSize = sizeof(pe);
        if (Process32FirstW(snap, &pe))
        {
            do
            {
                for (auto* name : kProcNames)
                {
                    if (_wcsicmp(pe.szExeFile, name) == 0)
                    {
                        bool keep = true;
                        if (_wcsicmp(name, L"Update.exe") == 0)
                        {
                            const HANDLE h = OpenProcess(
                                PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);
                            keep = false;
                            if (h)
                            {
                                wchar_t imgPath[MAX_PATH]{};
                                DWORD sz = MAX_PATH;
                                if (QueryFullProcessImageNameW(h, 0, imgPath, &sz))
                                {
                                    std::wstring p = imgPath;
                                    for (auto& c : p) c = static_cast<wchar_t>(towlower(c));
                                    if (p.find(L"\\discord\\") != std::wstring::npos ||
                                        p.find(L"\\discordptb\\") != std::wstring::npos ||
                                        p.find(L"\\discordcanary\\") != std::wstring::npos)
                                    {
                                        keep = true;
                                    }
                                }
                                CloseHandle(h);
                            }
                        }
                        if (keep)
                        {
                            out.push_back({static_cast<uint32_t>(pe.th32ProcessID), pe.szExeFile});
                        }
                        break;
                    }
                }
            }
            while (Process32NextW(snap, &pe));
        }
        CloseHandle(snap);
        return out;
    }

    bool ForceCloseDiscord()
    {
        const auto procs = FindRunningDiscord();
        if (procs.empty()) return true;

        for (const auto& p : procs)
        {
            const HANDLE h = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, p.pid);
            if (!h) continue;
            if (TerminateProcess(h, 1))
            {
                WaitForSingleObject(h, 2000);
            }
            CloseHandle(h);
        }

        Sleep(500);

        return FindRunningDiscord().empty();
    }

    InstallResult Uninstall(const unsigned clients)
    {
        InstallResult r;
        const auto dirs = DetectAppDirs();
        if (dirs.empty())
        {
            r.summary = L"No Discord installations found.";
            return r;
        }
        for (const auto& d : dirs)
        {
            if (clients & ClientOf(d))
            {
                if (RemoveFiles(d, r.failed)) ++r.touched;
                continue;
            }

            // the folders that keep the proxy must not copy it back
            const std::wstring ini = d + L"\\discord-proxy.ini";
            if (!FileExists(ini)) continue;
            if (clients & ChannelOf(d)) WritePrivateProfileStringW(L"replicate", L"app", L"0", ini.c_str());
            if (clients & kPhoenix) WritePrivateProfileStringW(L"replicate", L"phoenix", L"0", ini.c_str());
        }
        std::wostringstream ss;
        ss << L"Cleaned " << r.touched << L" folders";
        if (r.failed) ss << L"; " << r.failed << L" delete failure, close Discord";
        r.summary = ss.str();
        return r;
    }
} // namespace dpi
