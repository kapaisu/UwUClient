// cpp, windows x64, standalone diagnostic - external memory reads only, no injection, no
// hooking. Blind structural RE: starting from a known-good BasePart (via our already
// resolved BasePart.Primitive offset), heuristically discovers the FastCluster /
// FastClusterEntity / vector / vtable relationships that engine-chams writes against,
// since no struct dumper covers this renderer-internal object graph.
#include <windows.h>
#include "../../src/core/process.h"
#include "../../src/core/memory.h"
#include "../../src/core/syscalls.h"
#include "../../src/roblox/roblox.h"
#include "../../src/roblox/offsets.h"
#include "../../src/roblox/instance.h"

#include <cstdio>
#include <cstdint>
#include <vector>

namespace {

uintptr_t g_base = 0;
size_t    g_size = 0;

bool in_module(uintptr_t p) {
    return p >= g_base && p < g_base + g_size;
}

bool looks_heap(uintptr_t p) {
    return p > 0x10000ull && p < 0x7fffffffffffull && !in_module(p);
}

uint64_t read_u64(uintptr_t addr) {
    return lit::memory::read<uint64_t>(lit::roblox::ctx().proc, addr);
}

// walk backward from `p` looking for the nearest preceding qword that is
// itself a vtable-shaped pointer (in-module) - that marks the true start of
// the C++ object `p` is an embedded/sub-object field of
bool find_object_base(uintptr_t p, uintptr_t& base_out, uint32_t& sub_embed_out) {
    for (uint32_t back = 0; back <= 0x200; back += 8) {
        const uintptr_t candidate = p - back;
        const uint64_t first_qword = read_u64(candidate);
        if (in_module(static_cast<uintptr_t>(first_qword))) {
            base_out = candidate;
            sub_embed_out = back;
            return true;
        }
    }
    return false;
}

struct VecCandidate {
    uint32_t offset;
    uintptr_t begin, end;
    size_t count;
    uint64_t vtable_rva;
    bool consistent;
};

void scan_for_vectors(uintptr_t obj_base, size_t scan_bytes, std::vector<VecCandidate>& out) {
    for (uint32_t off = 0; off + 16 <= scan_bytes; off += 8) {
        const uint64_t begin = read_u64(obj_base + off);
        const uint64_t end   = read_u64(obj_base + off + 8);
        if (!looks_heap(static_cast<uintptr_t>(begin))) continue;
        if (end < begin) continue;
        const uint64_t bytes = end - begin;
        if (bytes == 0 || (bytes % 8) != 0) continue;
        const size_t count = bytes / 8;
        if (count == 0 || count > 64) continue;

        bool all_valid = true;
        uint64_t first_vtable_rva = 0;
        bool consistent = true;
        for (size_t i = 0; i < count; ++i) {
            const uint64_t elem = read_u64(static_cast<uintptr_t>(begin) + i * 8);
            if (!looks_heap(static_cast<uintptr_t>(elem))) { all_valid = false; break; }
            const uint64_t elem_vt = read_u64(static_cast<uintptr_t>(elem));
            if (!in_module(static_cast<uintptr_t>(elem_vt))) { all_valid = false; break; }
            const uint64_t rva = elem_vt - g_base;
            if (i == 0) first_vtable_rva = rva;
            else if (rva != first_vtable_rva) consistent = false;
        }
        if (!all_valid) continue;

        out.push_back({ off, static_cast<uintptr_t>(begin), static_cast<uintptr_t>(end), count, first_vtable_rva, consistent });
    }
}

}

int main() {
    lit::syscalls::init();
    if (!lit::roblox::attach()) { printf("attach failed\n"); return 1; }
    for (int i = 0; i < 30 && !lit::roblox::ctx().ready.load(); ++i) {
        lit::roblox::refresh_pointers();
        Sleep(100);
    }
    if (!lit::roblox::ctx().ready.load()) { printf("DataModel never ready\n"); return 1; }

    auto& c = lit::roblox::ctx();
    g_base = c.proc.base;
    g_size = c.proc.size;
    printf("module base=0x%llx size=0x%zx\n", (unsigned long long)g_base, g_size);

    if (!c.local_player) { printf("no local_player\n"); return 1; }
    const uint32_t o_model = lit::roblox::offsets::get("Player", "ModelInstance");
    const uintptr_t character = o_model ? lit::memory::read<uintptr_t>(c.proc, c.local_player + o_model) : 0;
    if (!character) { printf("no character model\n"); return 1; }

    uintptr_t base_part = lit::roblox::instance::find_child_by_name(character, "Head");
    if (!base_part) base_part = lit::roblox::instance::find_child_by_name(character, "HumanoidRootPart");
    if (!base_part) { printf("no reference BasePart found\n"); return 1; }
    printf("reference BasePart=0x%llx\n", (unsigned long long)base_part);

    const uint32_t o_prim = lit::roblox::offsets::get("BasePart", "Primitive");
    printf("BasePart.Primitive offset=0x%x -> 0x%llx\n", o_prim,
        (unsigned long long)lit::memory::read<uintptr_t>(c.proc, base_part + o_prim));

    printf("\n-- scanning BasePart+0x0..0x400 for polymorphic sub-object pointers --\n");
    for (uint32_t off = 0; off < 0x400; off += 8) {
        const uint64_t val = read_u64(base_part + off);
        if (!looks_heap(static_cast<uintptr_t>(val))) continue;
        const uint64_t first_qword = read_u64(static_cast<uintptr_t>(val));
        if (!in_module(static_cast<uintptr_t>(first_qword))) continue;

        const uint64_t vtable_rva = first_qword - g_base;
        printf("[+] BasePart+0x%03x = 0x%llx (direct vtable, rva=0x%llx)\n",
            off, (unsigned long long)val, (unsigned long long)vtable_rva);

        uintptr_t true_base = 0; uint32_t sub_embed = 0;
        if (find_object_base(static_cast<uintptr_t>(val), true_base, sub_embed) && sub_embed > 0) {
            const uint64_t true_vt = read_u64(true_base) - g_base;
            printf("    -> embedded sub-object: true_base=0x%llx sub_embed=0x%x true_vtable_rva=0x%llx\n",
                (unsigned long long)true_base, sub_embed, (unsigned long long)true_vt);
        }

        std::vector<VecCandidate> vecs;
        const uintptr_t scan_base = (sub_embed > 0) ? true_base : static_cast<uintptr_t>(val);
        scan_for_vectors(scan_base, 0x200, vecs);
        for (auto& v : vecs) {
            printf("      vector candidate @+0x%x: begin=0x%llx end=0x%llx count=%zu elem_vtable_rva=0x%llx%s\n",
                v.offset, (unsigned long long)v.begin, (unsigned long long)v.end, v.count,
                (unsigned long long)v.vtable_rva, v.consistent ? "" : " (INCONSISTENT elem vtables)");
        }
    }

    printf("\n-- targeted: BasePart+0x190 (matches reference repo's cluster_sub offset) --\n");
    const uint64_t cluster_sub = read_u64(base_part + 0x190);
    printf("BasePart+0x190 = 0x%llx\n", (unsigned long long)cluster_sub);
    if (looks_heap(static_cast<uintptr_t>(cluster_sub))) {
        uintptr_t true_base = 0; uint32_t sub_embed = 0;
        if (find_object_base(static_cast<uintptr_t>(cluster_sub), true_base, sub_embed)) {
            const uint64_t true_vt = read_u64(true_base) - g_base;
            printf("  -> FastCluster true_base=0x%llx sub_embed=0x%x vtable_rva=0x%llx\n",
                (unsigned long long)true_base, sub_embed, (unsigned long long)true_vt);

            printf("  scanning true_base+0x0..0x200 for entity vectors:\n");
            std::vector<VecCandidate> vecs;
            scan_for_vectors(true_base, 0x200, vecs);
            for (auto& v : vecs) {
                printf("    vector @+0x%x: begin=0x%llx end=0x%llx count=%zu elem_vtable_rva=0x%llx%s\n",
                    v.offset, (unsigned long long)v.begin, (unsigned long long)v.end, v.count,
                    (unsigned long long)v.vtable_rva, v.consistent ? "" : " (INCONSISTENT)");
            }
        } else {
            printf("  no preceding vtable found within 0x200 bytes back\n");
        }
    } else {
        printf("  not a plausible heap pointer\n");
    }

    printf("\n-- targeted: BasePart+0x138 stability check (outlier vtable family) --\n");
    for (int i = 0; i < 5; ++i) {
        const uint64_t node = read_u64(base_part + 0x138);
        const uint64_t vt = in_module(static_cast<uintptr_t>(node)) ? 0 : read_u64(static_cast<uintptr_t>(node));
        printf("  [%d] node=0x%llx vtable_rva=0x%llx\n", i, (unsigned long long)node,
            in_module(static_cast<uintptr_t>(vt)) ? (unsigned long long)(vt - g_base) : 0ull);
        Sleep(200);
    }

    printf("\ndone\n");
    return 0;
}
