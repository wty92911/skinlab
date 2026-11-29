// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
struct AttachmentBindingFixture {
    AttachmentImageFixture memory{};
    MinionBindingFixture f{};
    alignas(8) uint8_t registry[0x40]{},head[0x30]{},nodes[10][0x30]{},foreign[0x84]{},entities[4][0x288]{};
    static void put64(uint8_t* bytes,size_t at,uintptr_t value){std::memcpy(bytes+at,&value,8);}
    static void put32(uint8_t* bytes,size_t at,uint32_t value){std::memcpy(bytes+at,&value,4);}
    uintptr_t tree(size_t begin,size_t end,uintptr_t parent) {
        const auto nil=reinterpret_cast<uintptr_t>(head);if(begin==end)return nil;
        const auto middle=(begin+end)/2;auto* node=nodes[middle];const auto address=reinterpret_cast<uintptr_t>(node);
        put64(node,8,parent);put64(node,0,tree(begin,middle,address));put64(node,0x10,tree(middle+1,end,address));
        return address;
    }
    bool initialize() {
        if(!memory.image||!f.initialize())return false;
        put64(memory.image,AttachmentProbe::manager_slot,reinterpret_cast<uintptr_t>(registry));
        put64(memory.image,0x1000,f.slot);
        const auto nil=reinterpret_cast<uintptr_t>(head);head[0x19]=1;put64(registry,0x38,nil);
        put32(f.hero.data,0x80,100);put32(foreign,0x80,101);
        put32(nodes[0],0x20,100);put64(nodes[0],0x28,reinterpret_cast<uintptr_t>(f.hero.data));
        put32(nodes[1],0x20,101);put64(nodes[1],0x28,reinterpret_cast<uintptr_t>(foreign));
        for(size_t i=0;i<4;++i) {
            auto& pet=f.pets[i];auto* entity=entities[i];const char* model="QuinnValor";const uint32_t length=10;
            std::memcpy(pet.data+0x118,&model,8);put32(pet.data,0x120,length);
            std::memset(pet.data+0x568,0,16);put32(pet.data,0x80,200+uint32_t(i));put32(pet.data,0xb58,300+uint32_t(i));
            put32(entity,0x80,300+uint32_t(i));put32(entity,0x1b8,i==1?101:100);put32(entity,0x1bc,200+uint32_t(i));
            put64(entity,0,memory.base+AttachmentProbe::type_table);
            put32(nodes[i+2],0x20,200+uint32_t(i));put64(nodes[i+2],0x28,reinterpret_cast<uintptr_t>(pet.data));
            put32(nodes[i+6],0x20,300+uint32_t(i));put64(nodes[i+6],0x28,reinterpret_cast<uintptr_t>(entity));
        }
        put64(head,8,tree(0,10,nil));
        f.binding=MinionSkinBinding{};
        return f.binding.prepare(memory.base,memory.size,0x1000,0,"Quinn",GetCurrentThreadId(),&f,MinionBindingFixture::refresh)
            &&f.binding.initialize(f.owner)==SL_OK&&f.binding.ready;
    }
};
bool check_attachment_binding() {
    AttachmentBindingFixture fixture{};if(!fixture.initialize())return false;auto& f=fixture.f;
    // A counted but not-yet-attached bird is deferred during normal frames,
    // while restoration refuses to silently classify it as a foreign object.
    AttachmentBindingFixture::put32(f.pets[0].data,0xb58,0);f.set_skin(f.hero,24);
    if(f.frame()!=SL_OK||!f.is_skin(f.pets[0],0))return false;
    f.set_skin(f.hero,0);if(f.frame(true)!=SL_INCONSISTENT_STATE)return false;
    AttachmentBindingFixture::put32(f.pets[0].data,0xb58,300);
    if(f.frame(true)!=SL_OK)return false;
    f.set_skin(f.hero,24);
    if(f.frame()!=SL_OK||!f.is_skin(f.pets[0],24)||!f.is_skin(f.pets[1],0)||!f.is_skin(f.pets[2],0))return false;
    const auto refreshes=f.pets[0].refreshes;
    if(f.frame()!=SL_OK||f.pets[0].refreshes!=refreshes)return false;
    f.manager.count=3;f.set_skin(f.hero,1);
    if(f.frame()!=SL_OK||!f.is_skin(f.pets[0],1)||!f.is_skin(f.pets[2],1)||!f.is_skin(f.pets[1],0))return false;
    // Attachment-derived views use the same refresh, batch rollback and
    // restoration transaction as weak-source views.
    f.set_skin(f.hero,24);f.pets[2].failures=1;
    if(f.frame()!=SL_UPDATE_FAILED||!f.is_skin(f.pets[0],1)||!f.is_skin(f.pets[2],1))return false;
    f.set_skin(f.hero,0);
    if(f.frame(true)!=SL_OK||!f.is_skin(f.pets[0],0)||!f.is_skin(f.pets[2],0))return false;
    // A corrupt child backlink is rejected before touching any fields.
    AttachmentBindingFixture::put32(fixture.entities[0],0x1bc,999);f.set_skin(f.hero,24);
    if(f.frame()!=SL_INCONSISTENT_STATE||!f.is_skin(f.pets[0],0))return false;
    AttachmentBindingFixture::put32(fixture.entities[0],0x1bc,200);
    // Change the local bird's parent inside refresh. Neither stale rollback
    // nor later writes may cross that ownership change.
    f.after_refresh=[](MinionBindingFixture& data,size_t index) {
        uint32_t id=0,parent=101;uintptr_t entity=0;
        std::memcpy(&id,data.pets[index].data+0xb58,4);
        if(data.binding.attachment.lookup(id,entity)==1&&entity)
            std::memcpy(reinterpret_cast<void*>(entity+0x1b8),&parent,4);
    };
    const auto result=f.frame();
    if(result!=SL_RECOVERY_REQUIRED||!f.is_skin(f.pets[2],0))return false;
    f.set_skin(f.hero,0);if(f.frame(true)!=SL_OK)return false;
    AttachmentBindingFixture::put32(fixture.entities[0],0x1b8,100);
    return f.frame(true)==SL_OK&&f.is_skin(f.pets[0],0)&&f.is_skin(f.pets[2],0);
}
