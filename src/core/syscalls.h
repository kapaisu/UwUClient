
#pragma once

#include <cstdint>
#include <windows.h>
#include <winternl.h>

namespace lit::syscalls {

bool init();

NTSTATUS nt_read_virtual_memory(HANDLE process, PVOID base, PVOID buffer, SIZE_T size, PSIZE_T read);
NTSTATUS nt_write_virtual_memory(HANDLE process, PVOID base, PVOID buffer, SIZE_T size, PSIZE_T written);
NTSTATUS nt_query_information_process(HANDLE process, PROCESSINFOCLASS cls, PVOID info, ULONG len, PULONG ret_len);

}
