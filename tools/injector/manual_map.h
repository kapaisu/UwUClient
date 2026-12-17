// C++17/20, Windows 11, MSVC x64 - manual-map DLL injector (loader side)
#pragma once

#include <windows.h>
#include <string>

namespace injector {

// Manually maps dll_path into the process identified by pid: allocates RWX memory
// in the target, copies headers + sections, then runs a position-independent stub
// (copied in as raw bytes) that performs relocation fixups, import resolution and
// the DllMain(DLL_PROCESS_ATTACH) call - all from inside the target process, so no
// LoadLibrary call and no entry in the target's PEB module list (defeats the most
// basic "enumerate loaded modules" integrity check; a full VAD/thread-origin scan
// still sees the RWX region and the remote thread, so this is a floor, not a ceiling).
bool manual_map(DWORD pid, const std::wstring& dll_path);

}
