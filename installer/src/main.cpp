#include <windows.h>
#include <commctrl.h>

#include <array>
#include <string>

#include "install.h"
#include "resource.h"

namespace
{
    std::string WideToUtf8(const std::wstring& w)
    {
        if (w.empty()) return {};
        const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()),
                                    nullptr, 0, nullptr, nullptr);
        std::string out(static_cast<size_t>(n), '\0');
        WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()),
                            out.data(), n, nullptr, nullptr);
        return out;
    }

    std::wstring GetDlgText(const HWND hDlg, const int id, const int maxLen = 1024)
    {
        std::wstring buf(static_cast<size_t>(maxLen), L'\0');
        const UINT n = GetDlgItemTextW(hDlg, id, buf.data(), maxLen);
        buf.resize(n);
        return buf;
    }

    std::wstring TrimWs(const std::wstring& s)
    {
        auto isWs = [](const wchar_t c) { return c == L' ' || c == L'\t' || c == L'\r' || c == L'\n'; };
        size_t a = 0, b = s.size();
        while (a < b && isWs(s[a])) ++a;
        while (b > a && isWs(s[b - 1])) --b;
        return s.substr(a, b - a);
    }

    void PopulateUdpCombo(const HWND hDlg)
    {
        const HWND combo = GetDlgItem(hDlg, IDC_UDP_MODE);
        constexpr std::array<const wchar_t*, 5> items = {
            L"auto", L"quic", L"file", L"legacy", L"off",
        };
        for (auto* it : items)
        {
            SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(it));
        }
        SendMessageW(combo, CB_SETCURSEL, 0, 0);
    }

    void PopulateSchemeCombo(const HWND hDlg)
    {
        const HWND combo = GetDlgItem(hDlg, IDC_SCHEME);
        constexpr std::array<const wchar_t*, 2> items = {L"http", L"socks5"};
        for (auto* it : items)
        {
            SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(it));
        }
        SendMessageW(combo, CB_SETCURSEL, 0, 0);
    }

    struct PacketChoice
    {
        const wchar_t* label;
        dpi::PacketPreset preset;
    };

    constexpr std::array<PacketChoice, 4> kPacketChoices = {
        {
            {L"Built in QUIC", dpi::PacketPreset::Builtin},
            {L"QUIC google.com", dpi::PacketPreset::GoogleQuic},
            {L"QUIC dbankcloud.ru", dpi::PacketPreset::DbankQuic},
            {L"STUN", dpi::PacketPreset::Stun},
        }
    };

    void PopulatePacketCombo(const HWND hDlg)
    {
        const HWND combo = GetDlgItem(hDlg, IDC_PACKET);
        for (const auto& c : kPacketChoices)
        {
            SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(c.label));
        }
        SendMessageW(combo, CB_SETCURSEL, 1, 0);
    }

    dpi::PacketPreset ReadPacketPreset(const HWND hDlg)
    {
        const HWND combo = GetDlgItem(hDlg, IDC_PACKET);
        const int sel = static_cast<int>(SendMessageW(combo, CB_GETCURSEL, 0, 0));
        if (sel < 0 || sel >= static_cast<int>(kPacketChoices.size()))
        {
            return dpi::PacketPreset::Builtin;
        }
        return kPacketChoices[sel].preset;
    }

    struct ClientBox
    {
        int id;
        dpi::Client client;
    };

    constexpr std::array<ClientBox, 4> kClientBoxes = {
        {
            {IDC_CLIENT_STABLE, dpi::kStable},
            {IDC_CLIENT_PTB, dpi::kPtb},
            {IDC_CLIENT_CANARY, dpi::kCanary},
            {IDC_CLIENT_PHOENIX, dpi::kPhoenix},
        }
    };

    // missing clients stay checked and greyed out, so they get the proxy if they appear later
    void UpdateClientBoxes(const HWND hDlg, const bool initial)
    {
        const auto state = dpi::DetectClients();
        for (const auto& box : kClientBoxes)
        {
            const bool found = (state.found & box.client) != 0;
            EnableWindow(GetDlgItem(hDlg, box.id), found);
            if (!found)
                CheckDlgButton(hDlg, box.id, BST_CHECKED);
            else if (initial)
                CheckDlgButton(hDlg, box.id, !state.installed || (state.installed & box.client)
                                                 ? BST_CHECKED : BST_UNCHECKED);
        }
    }

    unsigned ReadClients(const HWND hDlg)
    {
        unsigned clients = 0;
        for (const auto& box : kClientBoxes)
        {
            if (IsDlgButtonChecked(hDlg, box.id) == BST_CHECKED) clients |= box.client;
        }
        return clients;
    }

    bool EnsureClientSelected(const HWND hDlg)
    {
        const auto found = dpi::DetectClients().found;
        if (!found || (ReadClients(hDlg) & found)) return true;
        MessageBoxW(hDlg, L"Select at least one client", L"Discord Proxy Installer", MB_OK | MB_ICONWARNING);
        return false;
    }

    void RefreshDetected(const HWND hDlg)
    {
        UpdateClientBoxes(hDlg, false);
        const HWND list = GetDlgItem(hDlg, IDC_DETECTED);
        SendMessageW(list, LB_RESETCONTENT, 0, 0);
        const auto dirs = dpi::DetectAppDirs();
        if (dirs.empty())
        {
            SendMessageW(list, LB_ADDSTRING, 0,
                         reinterpret_cast<LPARAM>(L"no Discord installations found"));
            SetDlgItemTextW(hDlg, IDC_STATUS,
                            L"No Discord installations found in %LocalAppData%");
            return;
        }
        for (const auto& d : dirs)
        {
            SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(d.c_str()));
        }
        std::wstring s = std::to_wstring(dirs.size()) + L" Discord install dir detected";
        if (const auto running = dpi::FindRunningDiscord(); !running.empty())
        {
            s += L"   Discord is running ";
            s += std::to_wstring(running.size());
            s += L" processes";
        }
        SetDlgItemTextW(hDlg, IDC_STATUS, s.c_str());
    }

    void SetProxyMode(const HWND hDlg, const int radioId)
    {
        CheckRadioButton(hDlg, IDC_RADIO_URL, IDC_RADIO_FIELDS, radioId);

        const BOOL urlOn = radioId == IDC_RADIO_URL;
        const BOOL fieldOn = !urlOn;
        EnableWindow(GetDlgItem(hDlg, IDC_PROXY_URL), urlOn);
        EnableWindow(GetDlgItem(hDlg, IDC_SCHEME), fieldOn);
        EnableWindow(GetDlgItem(hDlg, IDC_HOST), fieldOn);
        EnableWindow(GetDlgItem(hDlg, IDC_PORT), fieldOn);
        EnableWindow(GetDlgItem(hDlg, IDC_USER), fieldOn);
        EnableWindow(GetDlgItem(hDlg, IDC_PASS), fieldOn);
    }

    bool EnsureDiscordClosed(const HWND hDlg, const wchar_t* action)
    {
        const auto procs = dpi::FindRunningDiscord();
        if (procs.empty()) return true;

        std::wstring listing;
        for (const auto& p : procs)
        {
            listing += L"   ";
            listing += p.name;
            listing += L" (PID ";
            listing += std::to_wstring(p.pid);
            listing += L")\n";
        }

        std::wstring msg = L"Discord running:\n\n";
        msg += listing;
        msg += L"\nClose it before ";
        msg += action;
        msg += L"Yes to force close Discord to continue\n";
        msg += L"Cancel to abort";

        const int choice = MessageBoxW(hDlg, msg.c_str(), L"Discord Proxy Installer",
                                 MB_YESNOCANCEL | MB_ICONQUESTION | MB_DEFBUTTON1);
        if (choice == IDCANCEL) return false;
        if (choice == IDYES)
        {
            if (!dpi::ForceCloseDiscord())
            {
                MessageBoxW(hDlg,
                            L"Discord is still running\n"
                            L"Close it manually",
                            L"Discord Proxy Installer", MB_OK | MB_ICONERROR);
                return false;
            }
        }
        return true;
    }

    std::wstring BuildUrlFromFields(const HWND hDlg)
    {
        const HWND combo = GetDlgItem(hDlg, IDC_SCHEME);
        const int sel = static_cast<int>(SendMessageW(combo, CB_GETCURSEL, 0, 0));
        wchar_t scheme[32]{};
        if (sel >= 0)
        {
            SendMessageW(combo, CB_GETLBTEXT, sel, reinterpret_cast<LPARAM>(scheme));
        }
        else
        {
            wcscpy_s(scheme, L"http");
        }

        const std::wstring host = TrimWs(GetDlgText(hDlg, IDC_HOST, 256));
        const std::wstring port = TrimWs(GetDlgText(hDlg, IDC_PORT, 8));
        const std::wstring user = TrimWs(GetDlgText(hDlg, IDC_USER, 256));
        const std::wstring pass = GetDlgText(hDlg, IDC_PASS, 256);

        if (host.empty() || port.empty()) return {};

        std::wstring url = scheme;
        url += L"://";
        if (!user.empty())
        {
            url += user;
            url += L":";
            url += pass;
            url += L"@";
        }
        url += host;
        url += L":";
        url += port;
        return url;
    }

    std::wstring Utf8ToWide(const std::string& s)
    {
        if (s.empty()) return {};
        const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
        std::wstring out(static_cast<size_t>(n), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), n);
        return out;
    }

    // splits [scheme://][user:pass@]host:port into the manual fields
    bool FillProxyFields(const HWND hDlg, std::wstring url)
    {
        std::wstring scheme = L"http", user, pass;
        if (const auto p = url.find(L"://"); p != std::wstring::npos)
        {
            scheme = url.substr(0, p);
            url.erase(0, p + 3);
        }
        if (const auto at = url.rfind(L'@'); at != std::wstring::npos)
        {
            const std::wstring auth = url.substr(0, at);
            url.erase(0, at + 1);
            const auto colon = auth.find(L':');
            user = auth.substr(0, colon);
            if (colon != std::wstring::npos) pass = auth.substr(colon + 1);
        }
        const auto colon = url.rfind(L':');
        if (colon == std::wstring::npos) return false;

        const LRESULT sel = SendMessageW(GetDlgItem(hDlg, IDC_SCHEME), CB_FINDSTRINGEXACT, static_cast<WPARAM>(-1),
                                         reinterpret_cast<LPARAM>(scheme.c_str()));
        if (sel == CB_ERR) return false;
        SendMessageW(GetDlgItem(hDlg, IDC_SCHEME), CB_SETCURSEL, sel, 0);
        SetDlgItemTextW(hDlg, IDC_HOST, url.substr(0, colon).c_str());
        SetDlgItemTextW(hDlg, IDC_PORT, url.substr(colon + 1).c_str());
        SetDlgItemTextW(hDlg, IDC_USER, user.c_str());
        SetDlgItemTextW(hDlg, IDC_PASS, pass.c_str());
        return true;
    }

    void RestoreSettings(const HWND hDlg)
    {
        dpi::Settings s;
        s.packet = dpi::PacketPreset::GoogleQuic; // the default of the combo
        if (!dpi::LoadSettings(s)) return;

        const std::wstring url = Utf8ToWide(s.proxyUrl);
        if (!url.empty() && !FillProxyFields(hDlg, url))
        {
            SetDlgItemTextW(hDlg, IDC_PROXY_URL, url.c_str());
            SetProxyMode(hDlg, IDC_RADIO_URL);
        }
        const LRESULT mode = SendMessageW(GetDlgItem(hDlg, IDC_UDP_MODE), CB_FINDSTRINGEXACT,
                                          static_cast<WPARAM>(-1),
                                          reinterpret_cast<LPARAM>(Utf8ToWide(s.udpMode).c_str()));
        if (mode != CB_ERR) SendMessageW(GetDlgItem(hDlg, IDC_UDP_MODE), CB_SETCURSEL, mode, 0);
        SetDlgItemTextW(hDlg, IDC_RESEND, std::to_wstring(s.resendIntervalSec).c_str());
        for (size_t i = 0; i < kPacketChoices.size(); ++i)
        {
            if (kPacketChoices[i].preset == s.packet)
                SendMessageW(GetDlgItem(hDlg, IDC_PACKET), CB_SETCURSEL, i, 0);
        }
        CheckDlgButton(hDlg, IDC_VERBOSE_LOG, s.verboseLog ? BST_CHECKED : BST_UNCHECKED);
    }

    dpi::Settings ReadSettings(const HWND hDlg)
    {
        dpi::Settings s;

        const bool urlMode = IsDlgButtonChecked(hDlg, IDC_RADIO_URL) == BST_CHECKED;
        const std::wstring fromUrl = TrimWs(GetDlgText(hDlg, IDC_PROXY_URL));
        const std::wstring fromFields = BuildUrlFromFields(hDlg);
        std::wstring chosen;
        if (urlMode)
        {
            chosen = !fromUrl.empty() ? fromUrl : fromFields;
        }
        else
        {
            chosen = !fromFields.empty() ? fromFields : fromUrl;
        }
        s.proxyUrl = WideToUtf8(chosen);

        const HWND combo = GetDlgItem(hDlg, IDC_UDP_MODE);
        const int sel = static_cast<int>(SendMessageW(combo, CB_GETCURSEL, 0, 0));
        wchar_t mode[32]{};
        if (sel >= 0) SendMessageW(combo, CB_GETLBTEXT, sel, reinterpret_cast<LPARAM>(mode));
        s.udpMode = WideToUtf8(mode);
        if (s.udpMode.empty()) s.udpMode = "auto";

        const int v = _wtoi(GetDlgText(hDlg, IDC_RESEND, 16).c_str());
        s.resendIntervalSec = (v < 0) ? 0u : static_cast<uint32_t>(v);

        s.packet = ReadPacketPreset(hDlg);
        s.verboseLog = (IsDlgButtonChecked(hDlg, IDC_VERBOSE_LOG) == BST_CHECKED);
        s.clients = ReadClients(hDlg);

        return s;
    }

    void DoInstall(const HWND hDlg)
    {
        if (!EnsureClientSelected(hDlg)) return;
        if (!EnsureDiscordClosed(hDlg, L"installing")) return;
        const auto r = dpi::Install(ReadSettings(hDlg));
        SetDlgItemTextW(hDlg, IDC_STATUS, r.summary.c_str());
        const UINT icon = r.failed ? MB_ICONWARNING : MB_ICONINFORMATION;
        MessageBoxW(hDlg, r.summary.c_str(), L"Discord Proxy Installer", MB_OK | icon);
        RefreshDetected(hDlg);
    }

    void DoUninstall(const HWND hDlg)
    {
        if (!EnsureClientSelected(hDlg)) return;
        if (!EnsureDiscordClosed(hDlg, L"uninstalling")) return;
        const auto r = dpi::Uninstall(ReadClients(hDlg));
        SetDlgItemTextW(hDlg, IDC_STATUS, r.summary.c_str());
        const UINT icon = r.failed ? MB_ICONWARNING : MB_ICONINFORMATION;
        MessageBoxW(hDlg, r.summary.c_str(), L"Discord Proxy Installer", MB_OK | icon);
        RefreshDetected(hDlg);
    }

    INT_PTR CALLBACK DlgProc(const HWND hDlg, const UINT msg, const WPARAM wp, LPARAM /*lp*/)
    {
        switch (msg)
        {
        case WM_INITDIALOG:
            PopulateUdpCombo(hDlg);
            PopulateSchemeCombo(hDlg);
            PopulatePacketCombo(hDlg);
            SetDlgItemTextW(hDlg, IDC_RESEND, L"0");
            SetProxyMode(hDlg, IDC_RADIO_FIELDS);
            RestoreSettings(hDlg);
            UpdateClientBoxes(hDlg, true);
            RefreshDetected(hDlg);
            return TRUE;

        case WM_COMMAND:
            switch (LOWORD(wp))
            {
            case IDC_RADIO_URL:
                if (HIWORD(wp) == BN_CLICKED) SetProxyMode(hDlg, IDC_RADIO_URL);
                return TRUE;
            case IDC_RADIO_FIELDS:
                if (HIWORD(wp) == BN_CLICKED) SetProxyMode(hDlg, IDC_RADIO_FIELDS);
                return TRUE;

            case IDC_INSTALL: DoInstall(hDlg);
                return TRUE;
            case IDC_UNINSTALL: DoUninstall(hDlg);
                return TRUE;
            case IDC_REFRESH: RefreshDetected(hDlg);
                return TRUE;
            case IDCANCEL: EndDialog(hDlg, 0);
                return TRUE;
            default: break;
            }
            break;

        case WM_CLOSE:
            EndDialog(hDlg, 0);
            return TRUE;

        default: break;
        }
        return FALSE;
    }
} // namespace

int APIENTRY wWinMain(const HINSTANCE hInstance, HINSTANCE, LPWSTR, int)
{
    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&icc);
    DialogBoxParamW(hInstance, MAKEINTRESOURCEW(IDD_MAIN), nullptr, DlgProc, 0);
    return 0;
}
