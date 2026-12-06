// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Standalone test. Only touches a private allocation in this process.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <skinlab/profile_scan.h>
#include <cassert>
#include <cstring>
#include <cstdio>

static bool local_copy(uintptr_t address,void* out,size_t count) {
    SIZE_T done=0;
    return ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(address),out,count,&done)&&done==count;
}
#include "camera_zoom.h"

int main() {
    auto* page=static_cast<uint8_t*>(VirtualAlloc(nullptr,4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
    assert(page);
    const std::vector<uint8_t> code{0x75,0x0e,0x48,0x8b,0x83,0x10,0x02,0,0,0xf3,0x0f,0x10,0x40,0x28};
    skinlab::profile::Snapshot image{};
    image.image_size=4096;
    image.module_base=reinterpret_cast<uintptr_t>(page);
    image.ranges={{0,4096,true,true}};
    image.regions={{64,code}};
    image.copied_bytes=image.expected_bytes=code.size();
    image.complete=true;
    auto* site=page+64;
    CameraZoom missing;
    missing.locate(image);
    assert(!missing.address&&!missing.set(true)&&missing.set(false));
    std::memcpy(site,code.data(),code.size());
    image.complete=false;
    CameraZoom incomplete;
    incomplete.locate(image);
    assert(!incomplete.address);
    image.complete=true;
    auto duplicate=image;
    duplicate.regions.push_back({128,code});
    duplicate.copied_bytes=duplicate.expected_bytes=2*code.size();
    CameraZoom ambiguous;
    ambiguous.locate(duplicate);
    assert(!ambiguous.address);
    CameraZoom zoom;
    zoom.locate(image);
    assert(zoom.address==reinterpret_cast<uintptr_t>(site)&&!zoom.enabled);
    site[5]++;
    assert(!zoom.set(true)&&!zoom.enabled);
    site[5]--;
    DWORD old=0;
    assert(VirtualProtect(page,4096,PAGE_EXECUTE_READ,&old));
    assert(zoom.set(true)&&zoom.enabled&&*site==0x74&&zoom.set(true));
    MEMORY_BASIC_INFORMATION memory{};
    assert(VirtualQuery(site,&memory,sizeof(memory))&&memory.Protect==PAGE_EXECUTE_READ);
    assert(VirtualProtect(page,4096,PAGE_READWRITE,&old));
    *site=0xeb;
    assert(!zoom.set(false)&&zoom.enabled&&*site==0xeb);
    *site=0x74;
    assert(VirtualProtect(page,4096,PAGE_EXECUTE_READ,&old));
    assert(zoom.set(false)&&!zoom.enabled&&zoom.set(false));
    assert(!std::memcmp(site,code.data(),code.size()));
    assert(VirtualQuery(site,&memory,sizeof(memory))&&memory.Protect==PAGE_EXECUTE_READ);
    assert(VirtualFree(page,0,MEM_RELEASE));
    std::puts("Camera zoom checks passed");
}
