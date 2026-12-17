// C++17/20, Windows 11, MSVC x64 - manual-map DLL injector (loader side)
#include "manual_map.h"

#include <fstream>
#include <vector>
#include <cstdio>

namespace injector {

namespace {

// everything the remote stub needs, laid out as plain data so it survives a raw
// WriteProcessMemory copy into the target's address space
struct MapData {
    BYTE*  image_base;                                             // remote base of the copied image
    decltype(&LoadLibraryA)   fn_LoadLibraryA;
    decltype(&GetProcAddress) fn_GetProcAddress;
    decltype(&DisableThreadLibraryCalls) fn_DisableThreadLibraryCalls;
};

// runs INSIDE the target process via CreateRemoteThread. Must not touch any global/
// static data or call anything the compiler can't resolve through the MapData function
// pointers - there is no import table for *this* function, only for the mapped image.
// /GS- and noinline on this TU keep the compiler from inserting a security-cookie
// check or folding this into another function before we measure its byte range.
DWORD WINAPI remote_stub(LPVOID param) {
    auto* data = reinterpret_cast<MapData*>(param);
    BYTE* base = data->image_base;

    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    auto* nt  = reinterpret_cast<IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);

    // relocations: delta between where it was linked and where we actually landed
    const ptrdiff_t delta = reinterpret_cast<ptrdiff_t>(base) - nt->OptionalHeader.ImageBase;
    if (delta != 0 && nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC].Size) {
        auto* reloc = reinterpret_cast<IMAGE_BASE_RELOCATION*>(
            base + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC].VirtualAddress);
        const auto* reloc_end = reinterpret_cast<const BYTE*>(reloc) +
            nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC].Size;

        while (reinterpret_cast<const BYTE*>(reloc) < reloc_end && reloc->SizeOfBlock) {
            const DWORD count = (reloc->SizeOfBlock - sizeof(IMAGE_BASE_RELOCATION)) / sizeof(WORD);
            auto* entries = reinterpret_cast<WORD*>(reinterpret_cast<BYTE*>(reloc) + sizeof(IMAGE_BASE_RELOCATION));
            for (DWORD i = 0; i < count; ++i) {
                const WORD type   = entries[i] >> 12;
                const WORD offset = entries[i] & 0xFFF;
                if (type == IMAGE_REL_BASED_DIR64) {
                    auto* patch = reinterpret_cast<ptrdiff_t*>(base + reloc->VirtualAddress + offset);
                    *patch += delta;
                }
            }
            reloc = reinterpret_cast<IMAGE_BASE_RELOCATION*>(reinterpret_cast<BYTE*>(reloc) + reloc->SizeOfBlock);
        }
    }

    // imports: walk every descriptor, LoadLibraryA the dependency, GetProcAddress each thunk
    if (nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].Size) {
        auto* imp = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(
            base + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);

        for (; imp->Name; ++imp) {
            auto* mod_name = reinterpret_cast<char*>(base + imp->Name);
            HMODULE mod = data->fn_LoadLibraryA(mod_name);
            if (!mod) continue;

            auto* orig_thunk = reinterpret_cast<IMAGE_THUNK_DATA64*>(base + (imp->OriginalFirstThunk ? imp->OriginalFirstThunk : imp->FirstThunk));
            auto* iat_thunk  = reinterpret_cast<IMAGE_THUNK_DATA64*>(base + imp->FirstThunk);

            for (; orig_thunk->u1.AddressOfData; ++orig_thunk, ++iat_thunk) {
                FARPROC proc = nullptr;
                if (orig_thunk->u1.Ordinal & IMAGE_ORDINAL_FLAG64) {
                    proc = data->fn_GetProcAddress(mod, reinterpret_cast<LPCSTR>(orig_thunk->u1.Ordinal & 0xFFFF));
                } else {
                    auto* by_name = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base + orig_thunk->u1.AddressOfData);
                    proc = data->fn_GetProcAddress(mod, by_name->Name);
                }
                iat_thunk->u1.Function = reinterpret_cast<ULONGLONG>(proc);
            }
        }
    }

    // TLS callbacks run before DllMain on a real loader - mirror that here if the dll has any
    if (nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS].Size) {
        auto* tls = reinterpret_cast<IMAGE_TLS_DIRECTORY64*>(
            base + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS].VirtualAddress);
        if (auto* cb = reinterpret_cast<PIMAGE_TLS_CALLBACK*>(tls->AddressOfCallBacks)) {
            for (; *cb; ++cb) (*cb)(base, DLL_PROCESS_ATTACH, nullptr);
        }
    }

    data->fn_DisableThreadLibraryCalls(reinterpret_cast<HMODULE>(base));

    using DllMainFn = BOOL(WINAPI*)(HINSTANCE, DWORD, LPVOID);
    auto entry = reinterpret_cast<DllMainFn>(base + nt->OptionalHeader.AddressOfEntryPoint);
    entry(reinterpret_cast<HINSTANCE>(base), DLL_PROCESS_ATTACH, nullptr);
    return 0;
}

// one byte past remote_stub's last instruction: used only to measure how many bytes
// of this module's .text to copy into the target along with the function itself
void remote_stub_end() {}

}

bool manual_map(DWORD pid, const std::wstring& dll_path) {
    std::ifstream file(dll_path, std::ios::binary | std::ios::ate);
    if (!file) { std::fwprintf(stderr, L"[-] cannot open %s\n", dll_path.c_str()); return false; }
    const size_t size = static_cast<size_t>(file.tellg());
    file.seekg(0);
    std::vector<BYTE> image(size);
    file.read(reinterpret_cast<char*>(image.data()), size);

    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(image.data());
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) { std::fprintf(stderr, "[-] not a PE file\n"); return false; }
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(image.data() + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64) {
        std::fprintf(stderr, "[-] not an x64 PE\n");
        return false;
    }

    HANDLE proc = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    if (!proc) { std::fprintf(stderr, "[-] OpenProcess failed: %lu\n", GetLastError()); return false; }

    BYTE* remote_base = reinterpret_cast<BYTE*>(
        VirtualAllocEx(proc, nullptr, nt->OptionalHeader.SizeOfImage, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!remote_base) { std::fprintf(stderr, "[-] VirtualAllocEx failed: %lu\n", GetLastError()); CloseHandle(proc); return false; }

    // headers, then each section at its own virtual offset (keeps alignment/padding intact)
    WriteProcessMemory(proc, remote_base, image.data(), nt->OptionalHeader.SizeOfHeaders, nullptr);
    auto* section = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section) {
        if (section->SizeOfRawData == 0) continue;
        WriteProcessMemory(proc, remote_base + section->VirtualAddress,
            image.data() + section->PointerToRawData, section->SizeOfRawData, nullptr);
    }

    // kernel32 loads at the same base in every process on a given boot (shared system DLL,
    // not relocated per-process even with ASLR) - so these local addresses are also valid
    // inside the target, which is what lets the remote stub call them with no exports to walk
    MapData data{};
    data.image_base                  = remote_base;
    data.fn_LoadLibraryA              = LoadLibraryA;
    data.fn_GetProcAddress            = GetProcAddress;
    data.fn_DisableThreadLibraryCalls = DisableThreadLibraryCalls;

    void* remote_params = VirtualAllocEx(proc, nullptr, sizeof(MapData), MEM_COMMIT, PAGE_READWRITE);
    WriteProcessMemory(proc, remote_params, &data, sizeof(data), nullptr);

    const size_t stub_size = reinterpret_cast<BYTE*>(&remote_stub_end) - reinterpret_cast<BYTE*>(&remote_stub);
    void* remote_stub_mem = VirtualAllocEx(proc, nullptr, stub_size, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    WriteProcessMemory(proc, remote_stub_mem, reinterpret_cast<void*>(&remote_stub), stub_size, nullptr);

    HANDLE thread = CreateRemoteThread(proc, nullptr, 0,
        reinterpret_cast<LPTHREAD_START_