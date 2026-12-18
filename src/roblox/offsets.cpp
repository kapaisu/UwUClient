#include "offsets.h"
#include "../core/net.h"

#include <windows.h>
#include <shlobj.h>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <sstream>
#include <unordered_map>

#include <nlohmann/json.hpp>

#pragma comment(lib, "shell32.lib")

namespace fs = std::filesystem;
using json = nlohmann::json;

namespace lit::roblox::offsets {

namespace {
    std::mutex g_mtx;
    Status     g_status;
    std::unordered_map<std::string, std::unordered_map<std::string, uint32_t>> g_map;

    std::wstring appdata_path() {
        wchar_t* raw = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &raw))) {
            std::wstring p = raw;
            CoTaskMemFree(raw);
            return p;
        }
        return L"";
    }

    std::wstring localappdata_path() {
        wchar_t* raw = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &raw))) {
            std::wstring p = raw;
            CoTaskMemFree(raw);
            return p;
        }
        return L"";
    }

    fs::path cache_path_for(const std::string& version) {
        fs::path base = appdata_path();
        if (base.empty()) return {};
        base /= L"lit";
        base /= L"offsets";
        std::error_code ec;
        fs::create_directories(base, ec);
        base /= (version + ".json");
        return base;
    }

    void patch_known_gaps(std::unordered_map<std::string, std::unordered_map<std::string, uint32_t>>& tbl) {
        auto it = tbl.find("Camera");
        if (it == tbl.end()) return;
        auto& cam = it->second;

        auto field = [&](const char* name) -> uint32_t {
            auto f = cam.find(name);
            return f == cam.end() ? 0u : f->second;
        };

        const bool layout_matches =
            field("CameraSubject")   == 176 &&
            field("FieldOfView")     == 296 &&
            field("ImagePlaneDepth") == 724 &&
            field("CameraType")      == 288 &&
            field("Viewport")        == 644 &&
            field("ViewportSize")    == 708;

        if (!layout_matches) return;

        if (field("Position") == 0) cam["Position"] = 228;
        if (field("Rotation") == 0) cam["Rotation"] = 192;
    }

    bool parse_json(const std::string& body, std::string& version_out, uint32_t& count_out) {
        try {
            auto j = json::parse(body);
            std::unordered_map<std::string, std::unordered_map<std::string, uint32_t>> next;
            uint32_t total = 0;
            const auto& tbl = j.contains("Offsets") ? j["Offsets"] : j;
            for (auto it = tbl.begin(); it != tbl.end(); ++it) {
                if (!it->is_object()) continue;
                auto& inner = next[it.key()];
                for (auto f = it->begin(); f != it->end(); ++f) {
                    if (f->is_number()) {
                        inner[f.key()] = f->get<uint32_t>();
                        ++total;
                    }
                }
            }
            std::string ver;
            if (j.contains("Roblox Version") && j["Roblox Version"].is_string())
                ver = j["Roblox Version"].get<std::string>();

            patch_known_gaps(next);

            std::lock_guard lk(g_mtx);
            g_map = std::move(next);
            version_out = ver;
            count_out = total;
            return true;
        } catch (...) {
            return false;
        }
    }
}

std::string detect_roblox_version() {
    fs::path base = localappdata_path();
    if (base.empty()) return {};
    base /= L"Roblox";
    base /= L"Versions";

    std::error_code ec;
    if (!fs::exists(base, ec)) return {};

    fs::file_time_type newest{};
    std::string chosen;

    for (auto& e : fs::directory_iterator(base, ec)) {
        if (!e.is_directory()) continue;
        const auto name = e.path().filename().string();
        if (name.rfind("version-", 0) != 0) continue;
        if (!fs::exists(e.path() / L"RobloxPlayerBeta.exe", ec)) continue;

        auto t = fs::last_write_time(e.path(), ec);
        if (chosen.empty() || t > newest) {
            newest = t;
            chosen = name;
        }
    }
    return chosen;
}

void refresh(bool force_network, std::string_view explicit_version) {

    static constexpr const char* kPinnedVersion = "version-f5a60436d48947d3";

    std::string version(explicit_version);
    if (version.empty()) version = detect_roblox_version();
    if (version.empty()) version = kPinnedVersion;

    {
        std::lock_guard lk(g_mtx);
        g_status = Status{};
        g_status.version = version;
    }

    const fs::path cache = cache_path_for(version);

    if (!force_network && !cache.empty()) {
        std::ifstream f(cache, std::ios::binary);
        if (f.good()) {
            std::stringstream ss; ss << f.rdbuf();
            std::string ver_out;
            uint32_t count_out = 0;
            if (parse_json(ss.str(), ver_out, count_out) && count_out > 0) {
                std::lock_guard lk(g_mtx);
                g_status.source = Source::Cache;
                g_status.count  = count_out;
                if (!ver_out.empty()) g_status.version = ver_out;
                return;
            }
        }
    }

    {
        static const fs::path kLocalDumpRoot = LR"(C:\Users\Administrator\Desktop\Externals\Dump)";
        std::error_code ec;

        auto try_load = [&](const fs::path& p) -> bool {
            std::ifstream f(p, std::ios::binary);
            if (!f.good()) return false;
            std::stringstream ss; ss << f.rdbuf();
            std::string ver_out;
            uint32_t count_out = 0;
            if (!parse_json(ss.str(), ver_out, count_out) || count_out == 0) return false;

            std::lock_guard lk(g_mtx);
            g_status.source = Source::LocalDump;
            g_status.count  = count_out;
            if (!ver_out.empty()) g_status.version = ver_out;

            if (!cache.empty()) {
                std::ofstream cf(cache, std::ios::binary | std::ios::trunc);
                if (cf.good()) cf << ss.str();
            }
            return true;
        };

        if (fs::exists(kLocalDumpRoot / version / L"Offsets.json", ec) &&
            try_load(kLocalDumpRoot / version / L"Offsets.json")) {
            return;
        }

        fs::path newest;
        fs::file_time_type newest_t{};
        if (fs::exists(kLocalDumpRoot, ec)) {
            for (auto& e : fs::directory_iterator(kLocalDumpRoot, ec)) {
                if (!e.is_directory()) continue;
                if (e.path().filename().wstring().rfind(L"version-", 0) != 0) continue;
                auto candidate = e.path() / L"Offsets.json";
                if (!fs::exists(candidate, ec)) continue;
                auto t = fs::last_write_time(e.path(), ec);
                if (newest.empty() || t > newest_t) { newest_t = t; newest = candidate; }
            }
        }
        if (!newest.empty() && try_load(newest)) return;
    }

    const std::wstring versioned_url =
        L"https://uwudumper.vercel.app/" +
        std::wstring(version.begin(), version.end()) +
        L"/offsets.json";

    std::string body = net::http_get(versioned_url);
    if (body.empty()) body = net::http_get(L"https://uwudumper.vercel.app/offsets.json");

    if (body.empty()) {
        std::lock_guard lk(g_mtx);
        g_status.error = "network fetch failed (tried version-specific and fallback urls)";
        return;
    }

    std::string ver_out;
    uint32_t count_out = 0;
    if (!parse_json(body, ver_out, count_out) || count_out == 0) {
        std::lock_guard lk(g_mtx);
        g_status.error = "JSON parse failed";
        return;
    }

    if (!cache.empty()) {
        std::ofstream f(cache, std::ios::binary | std::ios::trunc);
        if (f.good()) f.write(body.data(), (std::streamsize)body.size());
    }

    std::lock_guard lk(g_mtx);
    g_status.source = Source::Network;
    g_status.count  = count_out;
    if (!ver_out.empty()) g_status.version = ver_out;
}

uint32_t get(std::string_view klass, std::string_view field) {
    std::lock_guard lk(g_mtx);
    auto it = g_map.find(std::string(klass));
    if (it == g_map.end()) return 0;
    auto jt = it->second.find(std::string(field));
    return jt == it->second.end() ? 0u : jt->second;
}

uint32_t get_or(std::string_view klass, std::string_view field, uint32_t fallback) {
    uint32_t v = get(klass, field);
    return v ? v : fallback;
}

const Status& status() {
    std::lock_guard lk(g_mtx);
    return g_status;
}

}
