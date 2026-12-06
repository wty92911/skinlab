// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Included by observe_hook.cpp. Only the current session's frame thread writes.
struct CameraZoom {
    uintptr_t address=0;
    uint8_t original[14]{};
    bool enabled=false,flush_pending=false;
    DWORD restore_protection=0;

    void locate(const skinlab::profile::Snapshot& image) {
        using namespace skinlab::profile;
        // LolInfiniteVision 53deb31, src/Constant.cpp (visionSwitch only).
        const auto rule=make_rule("camera_zoom","75 0E 48 8B 83 ?? ?? 00 00 F3 0F 10 40 28",Recipe::CallOrEntry);
        struct Read {uintptr_t base;uint8_t* bytes;} read{image.module_base,original};
        const auto results=analyze(image,{rule},[](void* data,uint32_t rva,void* out,size_t count) {
            auto& source=*static_cast<Read*>(data);
            if(count!=sizeof(CameraZoom::original)||!local_copy(source.base+rva,out,count))return false;
            std::memcpy(source.bytes,out,count);
            return true;
        },&read);
        if(results.front().state==State::RereadEqual)address=image.module_base+results.front().candidate.rva;
    }

    bool finish_write() {
        auto* site=reinterpret_cast<void*>(address);
        DWORD unused=0;
        if(restore_protection&&VirtualProtect(site,1,restore_protection,&unused))restore_protection=0;
        if(flush_pending&&FlushInstructionCache(GetCurrentProcess(),site,1))flush_pending=false;
        return !restore_protection&&!flush_pending;
    }
    bool set(bool value) {
        if(!finish_write())return false;
        if(value==enabled)return true;
        uint8_t live[sizeof(original)]{};
        if(!address||!local_copy(address,live,sizeof(live))||
           std::memcmp(live+1,original+1,sizeof(live)-1))return false;
        const uint8_t expected=enabled?0x74:original[0];
        if(live[0]!=expected)return false;
        auto* site=reinterpret_cast<uint8_t*>(address);
        DWORD previous=0;
        if(!VirtualProtect(site,1,PAGE_EXECUTE_READWRITE,&previous))return false;
        restore_protection=previous;
        const uint8_t next=value?0x74:original[0];
        // Only replace the byte we observed. Never undo another writer's change.
        if(__sync_bool_compare_and_swap(site,expected,next)) {
            enabled=value;
            flush_pending=true;
        }
        return finish_write()&&enabled==value;
    }
};
