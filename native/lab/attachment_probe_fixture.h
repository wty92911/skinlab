// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
struct AttachmentImageFixture {
    const uint32_t size=AttachmentProbe::invalid_id_slot+4096;
    uint8_t* image=static_cast<uint8_t*>(VirtualAlloc(nullptr,size,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
    uintptr_t base=reinterpret_cast<uintptr_t>(image);
    ~AttachmentImageFixture(){if(image)VirtualFree(image,0,MEM_RELEASE);}
    AttachmentImageFixture() {
        if(!image)return;
        std::memcpy(image+AttachmentProbe::actor_getter,AttachmentProbe::actor_code,sizeof(AttachmentProbe::actor_code));
        std::memcpy(image+AttachmentProbe::parent_getter,AttachmentProbe::parent_code,sizeof(AttachmentProbe::parent_code));
        std::memcpy(image+AttachmentProbe::lookup_entry,AttachmentProbe::lookup_code,sizeof(AttachmentProbe::lookup_code));
        std::memcpy(image+AttachmentProbe::type_getter,AttachmentProbe::type_code,sizeof(AttachmentProbe::type_code));
        std::memcpy(image+0x297e10,AttachmentProbe::child_code,sizeof(AttachmentProbe::child_code));
        const auto entry=base+AttachmentProbe::type_getter;
        std::memcpy(image+AttachmentProbe::type_table+8,&entry,8);
    }
    AttachmentImageFixture(const AttachmentImageFixture&)=delete;
    AttachmentImageFixture& operator=(const AttachmentImageFixture&)=delete;
};
bool check_attachment_probe() {
    AttachmentImageFixture memory{};if(!memory.image)return false;
    auto* image=memory.image;const auto base=memory.base;const auto size=memory.size;
    auto put64=[](uint8_t* bytes,size_t at,uintptr_t value){std::memcpy(bytes+at,&value,8);};
    auto put32=[](uint8_t* bytes,size_t at,uint32_t value){std::memcpy(bytes+at,&value,4);};
    AttachmentProbe probe{};
    if(!probe.bind(base,size))return false;
    image[AttachmentProbe::lookup_entry]^=1;
    AttachmentProbe rejected{};
    if(rejected.bind(base,size))return false;
    image[AttachmentProbe::lookup_entry]^=1;
    alignas(8) uint8_t manager[0x40]{},head[0x30]{},nodes[3][0x30]{};
    alignas(8) uint8_t hero[0x84]{},actor[0xb5c]{},entity[0x288]{};
    const uintptr_t objects[]={reinterpret_cast<uintptr_t>(hero),reinterpret_cast<uintptr_t>(actor),reinterpret_cast<uintptr_t>(entity)};
    const auto nil=reinterpret_cast<uintptr_t>(head);
    head[0x19]=1;put64(head,8,reinterpret_cast<uintptr_t>(nodes[1]));
    put64(manager,0x38,nil);put64(image,AttachmentProbe::manager_slot,reinterpret_cast<uintptr_t>(manager));
    for(size_t i=0;i<3;++i) {
        put64(nodes[i],0,nil);put64(nodes[i],8,nil);put64(nodes[i],0x10,nil);
        put32(nodes[i],0x20,100+uint32_t(i));put64(nodes[i],0x28,objects[i]);
    }
    put64(nodes[1],0,reinterpret_cast<uintptr_t>(nodes[0]));
    put64(nodes[1],0x10,reinterpret_cast<uintptr_t>(nodes[2]));
    put32(hero,0x80,100);put32(actor,0x80,101);put32(actor,0xb58,102);
    put32(entity,0x80,102);put32(entity,0x1b8,100);put32(entity,0x1bc,101);
    put64(entity,0,base+AttachmentProbe::type_table);
    for(uint32_t i=0;i<3;++i) {
        uintptr_t found=0;if(probe.lookup(100+i,found)!=1||found!=objects[i])return false;
    }
    uintptr_t found=1;
    if(probe.lookup(99,found)!=1||found)return false;
    SlAttachmentProbe out{};probe.capture(objects[1],objects[0],out);
    if(out.read_status!=1||!out.parent_is_player||out.parent!=objects[0]||out.address!=objects[2]
       ||out.actor_id!=101||out.player_id!=100||out.child_id!=101||out.parent_id!=100
       ||out.prefix_size!=sizeof(entity)||std::memcmp(out.prefix,entity,sizeof(entity)))return false;
    // No attachment, foreign child, wrong type and recycled network ID cannot
    // be mistaken for a stable local-parent relationship.
    put32(actor,0xb58,0);probe.capture(objects[1],objects[0],out);
    if(out.read_status!=1||out.address||out.parent_is_player||out.prefix_size)return false;
    put32(actor,0xb58,102);put32(entity,0x1bc,999);probe.capture(objects[1],objects[0],out);
    if(out.read_status!=1||out.parent_is_player)return false;
    put32(entity,0x1bc,101);put64(entity,0,base+AttachmentProbe::type_table+8);
    probe.capture(objects[1],objects[0],out);
    if(out.read_status!=7||out.parent_is_player||out.prefix_size)return false;
    put64(entity,0,base+AttachmentProbe::type_table);put32(entity,0x80,999);
    probe.capture(objects[1],objects[0],out);
    if(out.read_status!=5||out.prefix_size||out.parent_is_player)return false;
    put32(entity,0x80,102);
    // Bounded traversal rejects loops; an entity changing between reads
    // rejects the whole observation rather than retaining an asserted parent.
    put64(nodes[0],0,reinterpret_cast<uintptr_t>(nodes[0]));
    if(probe.lookup(99,found)!=3)return false;
    put64(nodes[0],0,nil);
    struct Mutation {uintptr_t entity;uint8_t* bytes;uint32_t reads=0;} mutation{objects[2],entity};
    fixture_read_context=&mutation;
    fixture_read_callback=[](void* context,uintptr_t at) {
        auto& value=*static_cast<Mutation*>(context);
        if(at==value.entity&&++value.reads==3)value.bytes[0x1b8]^=1;
    };
    probe.capture(objects[1],objects[0],out);
    fixture_read_callback=nullptr;fixture_read_context=nullptr;
    if(out.read_status!=5||out.prefix_size||out.parent_is_player)return false;
    put32(entity,0x1b8,100);
    struct RegistryMutation {uintptr_t entity;uint8_t* node;uintptr_t replacement;uint32_t reads=0;}
        registry{objects[2],nodes[0],objects[1]};
    fixture_read_context=&registry;
    fixture_read_callback=[](void* context,uintptr_t at) {
        auto& value=*static_cast<RegistryMutation*>(context);
        if(at==value.entity&&++value.reads==2)std::memcpy(value.node+0x28,&value.replacement,8);
    };
    probe.capture(objects[1],objects[0],out);
    fixture_read_callback=nullptr;fixture_read_context=nullptr;
    return out.read_status==5&&!out.prefix_size&&!out.parent_is_player;
}
