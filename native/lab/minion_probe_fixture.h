// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
bool check_minion_probe() {
    alignas(8) uint8_t hero[16384]{},pet[16384]{},manager[256]{};
    uintptr_t list[256]{},slot=reinterpret_cast<uintptr_t>(manager);uint64_t identity=9;
    const char* name="MalzaharVoidling";const auto length=uint32_t(std::strlen(name));
    std::memcpy(pet+0x98,&name,8);std::memcpy(pet+0xa0,&length,4);
    const uint32_t skin=18;std::memcpy(pet+0xb8,&skin,4);
    list[0]=reinterpret_cast<uintptr_t>(pet);list[1]=list[0];list[2]=1;
    const auto array=reinterpret_cast<uintptr_t>(list);std::memcpy(manager+8,&array,8);
    SlConfig config{};config.layout.character_stack_offset=0x80;config.object_data=hero;
    config.expected_generation=9;config.context=&identity;
    config.generation=[](void* context)->uint64_t{return *static_cast<uint64_t*>(context);};
    SlMinionProbe out{};
    collect_minion_probe(config,reinterpret_cast<uintptr_t>(&slot),1,0,0,0,0,"Malzahar",out);
    if(out.read_status!=1||out.array_count!=1||out.object_count!=1||out.player_size!=sizeof(hero)
       ||out.budget_exhausted||out.objects[0].address!=list[0]||out.objects[0].read_status!=1
       ||out.objects[0].prefix_size!=sizeof(pet)||std::strcmp(out.objects[0].model,name)
       ||std::memcmp(out.objects[0].prefix,pet,sizeof(pet))||list[0]!=list[1])return false;
    collect_minion_probe(config,reinterpret_cast<uintptr_t>(&slot),1,0,0,0,0,"Quinn",out);
    if(out.read_status!=1||out.object_count)return false;
    // A resource match alone never binds an owner adapter or a model form.
    struct Candidate {const char* champion;const char* model;bool forms;};
    const Candidate candidates[]={{"Teemo","TeemoMushroom",false},{"Orianna","OriannaBall",true},{"Quinn","QuinnValor",false}};
    for(const auto& candidate:candidates) {
        SummonSkinSync writer{};std::strcpy(writer.champion,candidate.champion);
        FormSkinSync forms{};forms.champion=candidate.champion;
        if(!writer.accepts(candidate.model)||forms.enabled()!=candidate.forms
           ||!minion_probe_model(candidate.champion,candidate.model)
           ||minion_probe_model("Malzahar",candidate.model))return false;
        name=candidate.model;const auto size=uint32_t(std::strlen(name));
        std::memcpy(pet+0x98,&name,8);std::memcpy(pet+0xa0,&size,4);
        const uint32_t count=1,capacity=256;
        std::memcpy(manager+16,&count,4);std::memcpy(manager+20,&capacity,4);
        alignas(8) uint8_t control[16]{};
        uintptr_t cell=reinterpret_cast<uintptr_t>(hero);
        const uintptr_t holder[]={reinterpret_cast<uintptr_t>(&cell),reinterpret_cast<uintptr_t>(control)};
        std::memcpy(pet+0x568,holder,sizeof(holder));
        const int32_t strong=2;std::memcpy(control+8,&strong,4);
        WeakSkinSource source{};source.member=0x568; // bind/body checks have their own fixture
        uint8_t before[sizeof(pet)]{};std::memcpy(before,pet,sizeof(before));
        collect_minion_probe(config,reinterpret_cast<uintptr_t>(&slot),1,0,0,0,0,candidate.champion,out,&source);
        if(out.read_status!=1||out.object_count!=1||out.source_member!=0x568
           ||out.objects[0].read_status!=1||!out.objects[0].counted_member
           ||out.objects[0].source_status!=1||out.objects[0].source_strong!=2
           ||out.objects[0].source_object!=reinterpret_cast<uintptr_t>(hero)
           ||out.objects[0].source_candidate_count!=1||out.objects[0].source_candidates[0].member!=0x568
           ||out.objects[0].source_candidates[0].entry_rva||out.objects[0].source_candidates[0].source!=reinterpret_cast<uintptr_t>(hero)
           ||std::strcmp(out.objects[0].model,name)||std::memcmp(before,pet,sizeof(before))
           ||std::memcmp(control+8,&strong,4))return false;
        // A capacity-tail match is still a candidate, with no owner assertion.
        list[0]=0;
        collect_minion_probe(config,reinterpret_cast<uintptr_t>(&slot),1,0,0,0,0,candidate.champion,out,&source);
        if(out.read_status!=1||out.object_count!=1||out.objects[0].counted_member
           ||out.objects[0].source_status||out.objects[0].source_candidate_count||std::memcmp(before,pet,sizeof(before)))return false;
        list[0]=list[1];
        collect_minion_probe(config,reinterpret_cast<uintptr_t>(&slot),1,0,0,0,0,candidate.champion,out);
        if(out.read_status!=1||out.object_count!=1||!out.objects[0].counted_member
           ||out.source_member||out.objects[0].source_status||out.objects[0].source_candidate_count!=1)return false;
    }
    if(minion_probe_model(nullptr,"TeemoMushroom")||minion_probe_model("Teemo",nullptr)
       ||minion_probe_model("Teemo","Jade_TeemoMushroom"))return false;
    identity=10;collect_minion_probe(config,reinterpret_cast<uintptr_t>(&slot),1,0,0,0,0,"Malzahar",out);
    if(out.read_status!=4||out.array_count||out.object_count)return false;
    identity=9;slot=1;collect_minion_probe(config,reinterpret_cast<uintptr_t>(&slot),1,0,0,0,0,"Malzahar",out);
    return out.read_status==2&&!out.array_count&&!out.object_count;
}
