
#include "syscalls.h"

#include <cstring>

namespace lit::syscalls {

namespace {

constexpr uint32_t fnv1a(const char* s) {
    uint32_t h = 2166136261u;
    while (*s) { h ^= static_cast<uint8_t>(*s++); h *= 16777619u; }
    return h;
}

constexpr uint32_t HASH_READ  = fnv1a("NtReadVirtualMemory");
constexpr uint32_t HASH_WRITE = fnv1a("NtWriteVirtualMemory");
constexpr uint32_t HASH_QUERY = fnv1a("NtQueryInformationProcess");

struct resolved_fn {
    uint16_t ssn = 0;
    uint64_t syscall_addr = 0;
    uint8_t* trampoline = nullptr;
};

resolved_fn g_read, g_write, g_query;

uint8_t* ntdll_base() {

    auto peb = reinterpret_cast<uint8_t*>(__readgsqword(0x60));
    auto ldr = *reinterpret_cast<uint8_t**>(peb + 0x18);
    auto list_head = ldr + 0x10;
    auto entry = *reinterpret_cast<uint8_t**>(list_head);

    auto cur = entry;
    for (int i = 0; i < 64; ++i) {
        auto base_dll_name = reinterpret_cast<UNICODE_STRING*>(cur + 0x58);
        if (base_dll_name->Buffer && base_dll_name->Length >= 18) {
            wchar_t name[16]{};
            size_t n = base_dll_name->Length / 2;
            if (n > 15) n = 15;
            memcpy(name, base_dll_name->Buffer, n * 2);
            for (auto& c : name) if (c >= L'A' && c <= L'Z') c += 32;
            if (wcscmp(name, L"ntdll.dll") == 0) {
                return *reinterpret_cast<uint8_t**>(cur + 0x30);
            }
        }
        cur = *reinterpret_cast<uint8_t**>(cur);
    }
    return nullptr;
}

bool find_export(uint8_t* base, uint32_t name_hash, uint8_t*& out) {
    auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (!dir.VirtualAddress) return false;

    auto exp = reinterpret_cast<IMAGE_EXPORT_DIRECTORY*>(base + dir.VirtualAddress);
    auto names = reinterpret_cast<uint32_t*>(base + exp->AddressOfNames);
    auto ords  = reinterpret_cast<uint16_t*>(base + exp->AddressOfNameOrdinals);
    auto funcs = reinterpret_cast<uint32_t*>(base + exp->AddressOfFunctions);

    for (uint32_t i = 0; i < exp->NumberOfNames; ++i) {
        auto name = reinterpret_cast<const char*>(base + names[i]);
        if (fnv1a(name) == name_hash) {
            out = base + funcs[ords[i]];
            return true;
        }
    }
    return false;
}

bool read_ssn(uint8_t* fn, uint16_t& ssn) {

    if (fn[0] == 0x4C && fn[1] == 0x8B && fn[2] == 0xD1 && fn[3] == 0xB8) {
        ssn = static_cast<uint16_t>(*reinterpret_cast<uint32_t*>(fn + 4));
        return true;
    }
    for (int i = 1; i <= 24; ++i) {
        uint8_t* down = fn + i * 32;
        if (down[0] == 0x4C && down[1] == 0x8B && down[2] == 0xD1 && down[3] == 0xB8) {
            ssn = static_cast<uint16_t>(*reinterpret_cast<uint32_t*>(down + 4)) - i;
            return true;
        }
        uint8_t* up = fn - i * 32;
        if (up[0] == 0x4C && up[1] == 0x8B && up[2] == 0xD1 && up[3] == 0xB8) {
            ssn = static_cast<uint16_t>(*reinterpret_cast<uint32_t*>(up + 4)) + i;
            return true;
        }
    }
    return false;
}

uint64_t find_syscall_gadget(uint8_t* fn) {
    for (int off = 0; off < 32; ++off)
        if (fn[off] == 0x0F && fn[off + 1] == 0x05 && fn[off + 2] == 0xC3)
            return reinterpret_cast<uint64_t>(fn + off);
    for (int i = 1; i <= 24; ++i) {
        uint8_t* down = fn + i * 32;
        for (int off = 0; off < 32; ++off)
            if (down[off] == 0x0F && down[off + 1] == 0x05 && down[off + 2] == 0xC3)
                return reinterpret_cast<uint64_t>(down + off);
        uint8_t* up = fn - i * 32;
        for (int off = 0; off < 32; ++off)
            if (up[off] == 0x0F && up[off + 1] == 0x05 && up[off + 2] == 0xC3)
                return reinterpret_cast<uint64_t>(up + off);
    }
    return 0;
}

uint8_t* build_trampoline(uint16_t ssn, uint64_t syscall_gadget) {

    static constexpr uint8_t tmpl[] = {
        0x4C, 0x8B, 0xD1,
        0xB8, 0x00, 0x00, 0x00, 0x00,
        0xFF, 0x25, 0x00, 0x00, 0x00, 0x00,
        0,0,0,0,0,0,0,0
    };
    auto buf = static_cast<uint8_t*>(VirtualAlloc(nullptr, sizeof(tmpl), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!buf) return nullptr;
    memcpy(buf, tmpl, sizeof(tmpl));
    *reinterpret_cast<uint32_t*>(buf + 4) = ssn;
    *reinterpret_cast<uint64_t*>(buf + 14) = syscall_gadget;
    DWORD old;
    VirtualProtect(buf, sizeof(tmpl), PAGE_EXECUTE_READ, &old);
    return buf;
}

bool resolve(uint8_t* ntdll, uint32_t hash, resolved_fn& out) {
    uint8_t* fn = nullptr;
    if (!find_export(ntdll, hash, fn)) return false;
    if (!read_ssn(fn, out.ssn)) return false;
    out.syscall_addr = find_syscall_gadget(fn);
    if (!out.syscall_addr) return false;
    out.trampoline = build_trampoline(out.ssn, out.syscall_addr);
    return out.trampoline != nullptr;
}

}

bool init() {
    auto base = ntdll_base();
    if (!base) return false;
    return resolve(base, HASH_READ, g_read)
        && resolve(base, HASH_WRITE, g_write)
        && resolve(base, HASH_QUERY, g_query);
}

NTSTATUS nt_read_virtual_memory(HANDLE process, PVOID addr, PVOID buffer, SIZE_T size, PSIZE_T read) {
    using fn_t = NTSTATUS(NTAPI*)(HANDLE, PVOID, PVOID, SIZE_T, PSIZE_T);
    return reinterpret_cast<fn_t>(g_read.trampoline)(process, addr, buffer, size, read);
}

NTSTATUS nt_write_virtual_memory(HANDLE process, PVOID addr, PVOID buffer, SIZE_T size, PSIZE_T written) {
    using fn_t = NTSTATUS(NTAPI*)(HANDLE, PVOID, PVOID, SIZE_T, PSIZE_T);
    return reinterpret_cast<fn_t>(g_write.trampoline)(process, addr, buffer, size, written);
}

NTSTATUS nt_query_information_process(HANDLE process, PROCESSINFOCLASS cls, PVOID info, ULONG len, PULONG ret_len) {
    using fn_t = NTSTATUS(NTAPI*)(HANDLE, PROCESSINFOCLASS, PVOID, ULONG, PULONG);
    return reinterpret_cast<fn_t>(g_query.trampoline)(process, cls, info, len, ret_len);
}

}
