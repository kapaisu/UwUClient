// cpp, windows x64, standalone diagnostic - external memory reads only (reuses lit's own
// process/memory/roblox/instance modules), no injection, no hooking. Walks the live
// DataModel looking for existing "Highlight" instances to confirm whether the
// find-and-repoint approach to engine chams has anything to latch onto.
#include "../../src/core/process.h"
#include "../../src/core/memory.h"
#include "../../src/core/syscalls.h"
#include "../../src/roblox/roblox.h"
#include "../../src/roblox/instance.h"

#include <windows.h>
#include <cstdio>
#include <string>
#include <vector>

namespace {

void walk(uintptr_t inst, int depth, int& found, int max_depth) {
    if (!inst || depth > max_depth) return;
    for (auto c : lit::roblox::instance::children(inst)) {
        auto cls = lit::roblox::instance::class_name(c);
        if (cls == "Highlight") {
            auto nm = lit::roblox::instance::name(c);
            printf("[found] Highlight '%s' at 0x%llx (depth=%d)\n", nm.c_str(), (unsigned long long)c, depth);
            ++found;
        }
        walk(c, depth + 1, found, max_depth);
    }
}

}

int main() {
    lit::syscalls::init();

    if (!lit::roblox::attach()) {
        printf("could not attach to RobloxPlayerBeta.exe\n");
        return 1;
    }
    for (int i = 0; i < 20 && !lit::roblox::ctx().ready.load(); ++i) {
        lit::roblox::refresh_pointers();
        Sleep(100);
    }
    if (!lit::roblox::ctx().ready.load()) {
        printf("DataModel never became ready\n");
        return 1;
    }

    auto& c = lit::roblox::ctx();
    printf("data_model=0x%llx workspace=0x%llx\n", (unsigned long long)c.data_model, (unsigned long long)c.workspace);

    int found = 0;
    printf("-- scanning workspace --\n");
    walk(c.workspace, 0, found, 8);

    if (c.local_player) {
        printf("-- scanning local player's PlayerGui --\n");
        auto player_gui = lit::roblox::instance::find_child_by_name(c.local_player, "PlayerGui");
        walk(player_gui, 0, found, 8);
    }

    printf("total Highlight instances found: %d\n", found);
    return 0;
}
