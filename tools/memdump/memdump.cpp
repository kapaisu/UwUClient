// cpp, windows x64, standalone tool: dump a live module's code/rdata region via plain RPM
// (PROCESS_VM_READ only - no debug APIs, no injection) for offline signature scanning,
// since Hyperion-packed binaries on disk don't contain the real, unpacked code
#include <windows.h>
#include <psapi.h>
#include <tlhelp32.h>
#include <cstdio>
#include <string>
#include <vector>

#pragma comment(lib, "psapi.lib")

static DWORD find_pid(const wchar_t* image_name) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe{ sizeof(pe) };
    DWORD found = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, image_name) == 0) { found = pe.th32ProcessID; break; }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return found;
}

int wmain(int argc, wchar_t** argv) {
    if (argc < 2) {
        wprintf(L"usage: memdump.exe <out_path> [image_name=RobloxPlayerBeta.exe]\n");
        return 1;
    }
    const wchar_t* out_path = argv[1];
    const wchar_t* image = argc > 2 ? argv[2] : L"RobloxPlayerBeta.exe";

    DWORD pid = find_pid(image);
    if (!pid) { wprintf(L"process not found: %s\n", image); return 1; }

    HANDLE h = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid);
    if (!h) { wprintf(L"OpenProcess failed: %lu\n", GetLastError()); return 1; }

    HMODULE mod = nullptr;
    DWORD needed = 0;
    EnumProcessModulesEx(h, &mod, sizeof(mod), &needed, LIST_MODULES_ALL);

    MODULEINFO info{};
    if (!GetModuleInformation(h, mod, &info, sizeof(info))) {
        wprintf(L"GetModuleInformation failed\n");
        CloseHandle(h);
        return 1;
    }

    const uintptr_t base = reinterpret_cast<uintptr_t>(info.lpBaseOfDll);
    const size_t size = info.SizeOfImage;
    wprintf(L"base=0x%llx size=0x%zx (%zu MB)\n", (unsigned long long)base, size, size / (1024 * 1024));

    std::vector<uint8_t> buf(size, 0);
    constexpr size_t chunk = 0x100000;
    for (size_t off = 0; off < size; off += chunk) {
        const size_t take = min(chunk, size - off);
        SIZE_T got = 0;
        ReadProcessMemory(h, reinterpret_cast<LPCVOID>(base + off), buf.data() + off, take, &got);
        // unreadable regions (guard pages, PAGE_NOACCESS) are left zeroed - fine for a signature scan
    }
    CloseHandle(h);

    FILE* f = nullptr;
    _wfopen_s(&f, out_path, L"wb");
    if (!f) { wprintf(L"could not open output file\n"); return 1; }
    fwrite(buf.data(), 1, buf.size(), f);
    fclose(f);

    wprintf(L"wrote %zu bytes to %s\n", buf.size(), out_path);
    wprintf(L"base_for_loader=0x%llx\n", (unsigned long long)base);
    return 0;
}
