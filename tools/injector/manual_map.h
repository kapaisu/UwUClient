
#pragma once

#include <windows.h>
#include <string>

namespace injector {

bool manual_map(DWORD pid, const std::wstring& dll_path);

}
