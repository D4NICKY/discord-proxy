#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace dpi
{
    enum class PacketPreset
    {
        Builtin = 0,
        GoogleQuic, // quic_initial_www_google_com.bin
        DbankQuic, // quic_initial_dbankcloud_ru.bin
        Stun, // stun.bin
    };

    // bits for the client checkboxes
    enum Client : unsigned
    {
        kStable = 1u << 0, // app-* with Discord.exe
        kPtb = 1u << 1,
        kCanary = 1u << 2,
        kPhoenix = 1u << 3, // phoenix-*, any channel
        kAllClients = kStable | kPtb | kCanary | kPhoenix,
    };

    struct ClientState
    {
        unsigned found = 0; // clients present on this PC
        unsigned installed = 0; // clients that have the proxy now
    };

    struct Settings
    {
        std::string proxyUrl;
        std::string udpMode = "auto";
        uint32_t resendIntervalSec = 0;
        PacketPreset packet = PacketPreset::Builtin;
        bool verboseLog = false;
        unsigned clients = kAllClients;
    };

    struct InstallResult
    {
        int touched = 0;
        int failed = 0;
        std::wstring summary;
    };

    std::vector<std::wstring> DetectAppDirs();
    // settings of the last Install, false if there are none
    bool LoadSettings(Settings& out);
    InstallResult Install(const Settings& s);
    ClientState DetectClients();
    // removes the proxy from the selected clients only
    InstallResult Uninstall(unsigned clients);

    struct RunningProc
    {
        uint32_t pid;
        std::wstring name;
    };

    std::vector<RunningProc> FindRunningDiscord();

    bool ForceCloseDiscord();
} // namespace dpi
