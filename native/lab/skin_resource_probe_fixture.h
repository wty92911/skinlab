// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
bool check_skin_resource_probe() {
    uint8_t image[8192]{},object[0x300]{};uintptr_t entries[11]{},table=reinterpret_cast<uintptr_t>(entries);
    const auto base=reinterpret_cast<uintptr_t>(image);
    const auto& notify18=SkinResourceUpdate::notify18;
    const auto& notify20=SkinResourceUpdate::notify20;
    std::memcpy(image+0x100+0x5b7,notify18,sizeof(notify18));std::memcpy(image+0x100+0x605,notify20,sizeof(notify20));
    std::memcpy(image+0x100,SkinResourceUpdate::entry,sizeof(SkinResourceUpdate::entry));
    std::memcpy(image+0x100+0x576,SkinResourceUpdate::notification_flow,sizeof(SkinResourceUpdate::notification_flow));
    if(!SkinResourceUpdate::admitted(base,sizeof(image),0x100))return false;
    image[0x100+0x5b7]^=1;
    if(SkinResourceUpdate::admitted(base,sizeof(image),0x100))return false;
    image[0x100+0x5b7]^=1;
    // Keeping both virtual-call windows is insufficient: changed conditional
    // control flow or argument storage must reject the read-only interpretation.
    image[0x100+0x576+8]^=1;
    if(SkinResourceUpdate::admitted(base,sizeof(image),0x100))return false;
    image[0x100+0x576+8]^=1;image[0x100]^=1;
    if(SkinResourceUpdate::admitted(base,sizeof(image),0x100))return false;
    image[0x100]^=1;
    for(auto& entry:entries)entry=base+0x1000;
    image[0x1000]=0xc3;
    const auto owner=reinterpret_cast<uintptr_t>(&table);std::memcpy(object+0x100+0x130,&owner,8);
    uint64_t identity=9;SlConfig config{};config.object_data=object;config.layout.character_stack_offset=0x100;
    config.context=&identity;config.expected_generation=9;
    config.generation=[](void* context)->uint64_t{return *static_cast<uint64_t*>(context);};
    SlSkinResourceProbe probe{};SlCodeProbe code[SL_CODE_PROBES]{};
    collect_skin_resource_probe(config,base,sizeof(image),0x100,probe,code);
    if(probe.read_status!=1||probe.owner!=owner||probe.table!=table||probe.owner_member!=0x130)return false;
    for(size_t i=0;i<9;++i)if(code[i].rva!=0x1000||code[i].size!=4096||code[i].bytes[0]!=0xc3)return false;
    // Synthetic callbacks are never executed; the sample byte is just RET.
    if(code[9].size||entries[3]!=base+0x1000)return false;
    image[0x100+0x5b7]^=1;
    collect_skin_resource_probe(config,base,sizeof(image),0x100,probe,code);
    if(probe.read_status!=3||code[0].size)return false;
    image[0x100+0x5b7]^=1;
    struct Change {uintptr_t* entries;uintptr_t trigger;} change{entries,base+0x1000};
    fixture_read_context=&change;fixture_read_callback=[](void* context,uintptr_t address) {
        auto& value=*static_cast<Change*>(context);
        if(address==value.trigger){fixture_read_callback=nullptr;value.entries[3]=0;}
    };
    collect_skin_resource_probe(config,base,sizeof(image),0x100,probe,code);
    fixture_read_callback=nullptr;fixture_read_context=nullptr;
    if(probe.read_status!=5||code[0].size||probe.owner)return false;
    identity=10;collect_skin_resource_probe(config,base,sizeof(image),0x100,probe,code);
    return probe.read_status==4&&!code[0].size;
}

bool check_skin_resource_update() {
    struct Stack {
        uint8_t memory[0x80]{};
        uint32_t cooldowns[4]{12,34,56,78},evolution=5,weapon=3,refreshes=0,reloads=0,failures=0;
    };
    struct Fixture {uint8_t prefix[0x80]{};Stack stack;} fixture;
    auto engine=+[](void* context,bool preserve_spells) {
        auto& stack=*static_cast<Stack*>(context);++stack.refreshes;
        // Model the destructive notification instead of only asserting a bool:
        // replacing spell slots loses their cooldown and dynamic spell identity.
        if(!preserve_spells) {
            ++stack.reloads;for(auto& cooldown:stack.cooldowns)cooldown=0;
            stack.evolution=0;stack.weapon=0;
        }
    };
    SlConfig config{};config.struct_size=sizeof(config);config.abi_version=SL_ABI_VERSION;
    config.binding_kind=SL_BINDING_LOCAL_FIXTURE;config.object_data=&fixture;config.object_size=sizeof(fixture);
    config.layout={0x20,0x80,0x38,28,0x5050669b,0,2,0x57e1606e,0x0d37fa35};
    config.expected_generation=9;config.context=reinterpret_cast<void*>(engine);
    config.generation=[](void*)->uint64_t{return 9;};
    config.skin_allowed=[](void*,int32_t skin)->int{return skin>=0&&skin<=3;};
    config.refresh=[](void* context,void* stack,int force) {
        if(force!=1)return 0;
        SkinResourceUpdate::invoke(reinterpret_cast<uintptr_t>(context),stack);
        auto& value=*static_cast<Stack*>(stack);
        if(value.failures){--value.failures;return 0;}
        return 1;
    };
    skinlab::fields::write(config,skinlab::fields::encoded(config.layout,0));
    SlApi api{};api.struct_size=sizeof(api);SlRuntime* runtime=nullptr;
    if(skinlab_get_api(SL_ABI_VERSION,&api)!=SL_OK||api.create(&config,&runtime)!=SL_OK)return false;
    auto preserved=[&] {
        const uint32_t cooldowns[]={12,34,56,78};const auto& stack=fixture.stack;
        return !stack.reloads&&!std::memcmp(stack.cooldowns,cooldowns,sizeof(cooldowns))
            &&stack.evolution==5&&stack.weapon==3;
    };
    bool ok=api.apply(runtime,1)==SL_OK&&preserved()&&api.apply(runtime,2)==SL_OK&&preserved();
    const auto calls=fixture.stack.refreshes;
    ok=ok&&api.apply(runtime,2)==SL_OK&&fixture.stack.refreshes==calls;
    fixture.stack.failures=1;
    ok=ok&&api.apply(runtime,3)==SL_UPDATE_FAILED&&preserved()&&skinlab::fields::read(config).skin==2;
    ok=ok&&api.restore(runtime)==SL_OK&&preserved()&&skinlab::fields::read(config).skin==0;
    ok=ok&&api.apply(runtime,1)==SL_OK;
    const auto destroyed=api.destroy(&runtime);
    return ok&&destroyed==SL_OK&&!runtime&&preserved()&&skinlab::fields::read(config).skin==0
        &&fixture.stack.refreshes==7;
}
