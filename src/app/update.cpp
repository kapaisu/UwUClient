#include "update.h"
#include "version.h"
#include "../core/net.h"
#include "../core/log.h"

#include <windows.h>
#include <nlohmann/json.hpp>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cstring>

using json = nlohmann::json;

namespace lit::app::update {

namespace {

std::string trim(std::string s) {
    auto not_space = [](unsigned char c) { return !std::isspace(c); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), not_space));
    s.erase(std::find_if(s.rbegin(), s.rend(), not_space).base(), s.end());
    return s;
}

std::wstring widen(const std::string& s) {
    if (s.empty()) return {};
    const int len = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring out(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), out.data(), len);
    return out;
}

bool ends_with_ci(const std::string& s, const char* suffix) {
    const size_t n = strlen(suffix);
    if (s.size() < n) return false;
    return std::equal(s.end() - n, s.end(), suffix, [](char a, char b) {
        return std::tolower((unsigned char)a) == std::tolower((unsigned char)b);
    });
}

std::string find_exe_asset_url(const std::string& release_json) {
    try {
        auto j = json::parse(release_json);
        if (!j.contains("assets") || !j["assets"].is_array()) return {};
        for (auto& asset : j["assets"]) {
            if (!asset.contains("name") || !asset.contains("browser_download_url")) continue;
            const std::string name = asset["name"].get<std::string>();
            if (ends_with_ci(name, ".exe"))
                return asset["browser_download_url"].get<std::string>();
        }
    } catch (...) {}
    return {};
}

bool spawn_swap_helper(const std::wstring& new_path, const std::wstring& target_path) {
    wchar_t temp_dir[MAX_PATH]{};
    GetTempPathW(MAX_PATH, temp_dir);
    const std::wstring script_path = std::wstring(temp_dir) + L"uwuclient_update.bat";

    const DWORD pid = GetCurrentProcessId();
    std::wstringstream ss;
    ss << L"@echo off\r\n"
       << L":wait\r\n"
       << L"tasklist /fi \"PID eq " << pid << L"\" | find \"" << pid << L"\" >nul\r\n"
       << L"if not errorlevel 1 (\r\n"
       << L"  timeout /t 1 /nobreak >nul\r\n"
       << L"  goto wait\r\n"
       << L")\r\n"
       << L"move /y \"" << new_path << L"\" \"" << target_path << L"\"\r\n"
       << L"start \"\" \"" << target_path << L"\"\r\n"
       << L"del \"%~f0\"\r\n";

    {
        std::wofstream f(script_path, std::ios::binary);
        if (!f.good()) return false;
        f << ss.str();
    }

    STARTUPINFOW si{ sizeof(si) };
    PROCESS_INFORMATION pi{};
    std::wstring cmdline = L"cmd.exe /c \"" + script_path + L"\"";
    const bool ok = CreateProcessW(nullptr, cmdline.data(), nullptr, nullptr, FALSE,
        CREATE_NO_WINDOW | DETACHED_PROCESS, nullptr, nullptr, &si, &pi);
    if (ok) { CloseHandle(pi.hProcess); CloseHandle(pi.hThread); }
    return ok;
}

}

bool check_and_apply() {
    const std::string remote_raw = net::http_get(L"https://raw.githubusercontent.com/kapaisu/UwUClient/main/v.txt");
    const std::string remote_ver = trim(remote_raw);
    if (remote_ver.empty()) {
        core::log::line("[update] could not fetch v.txt, skipping update check");
        return false;
    }
    if (remote_ver == kVersion) {
        core::log::line("[update] up to date (" + std::string(kVersion) + ")");
        return false;
    }
    core::log::line("[update] local=" + std::string(kVersion) + " remote=" + remote_ver + " - fetching latest release");

    const std::string release_json = net::http_get(L"https://api.github.com/repos/kapaisu/UwUClient/releases/latest");
    if (release_json.empty()) {
        core::log::line("[update] releases/latest fetch failed");
        return false;
    }

    const std::string asset_url = find_exe_asset_url(release_json);
    if (asset_url.empty()) {
        core::log::line("[update] no .exe asset found on latest release");
        return false;
    }

    const std::string exe_bytes = net::http_get(widen(asset_url));
    if (exe_bytes.empty()) {
        core::log::line("[update] asset download failed: " + asset_url);
        return false;
    }

    wchar_t self_path[MAX_PATH]{};
    GetModuleFileNameW(nullptr, self_path, MAX_PATH);
    std::wstring target_path(self_path);
    const std::wstring new_path = target_path + L".update";

    {
        std::ofstream f(new_path, std::ios::binary | std::ios::trunc);
        if (!f.good()) { core::log::line("[update] could not write staged exe"); return false; }
        f.write(exe_bytes.data(), (std::streamsize)exe_bytes.size());
    }

    if (!spawn_swap_helper(new_path, target_path)) {
        core::log::line("[update] failed to spawn swap helper");
        DeleteFileW(new_path.c_str());
        return false;
    }

    core::log::line("[update] staged " + remote_ver + ", swap helper launched - exiting for the swap");
    return true;
}

}
