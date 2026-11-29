// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Included in observe_hook.cpp's private namespace. Analysis-only PE: current
// EXE headers and nonwritable readable sections, never writable game state.
void capture_runtime_image(const skinlab::profile::Snapshot& image,uint32_t pid,uint64_t nonce) {
    constexpr uint32_t limit=128u*1024u*1024u;
    const auto base=image.module_base;
    if(!image.complete||!base||base!=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))
       ||pid!=GetCurrentProcessId()||!nonce||!image.image_size||image.image_size>limit
       ||base>UINTPTR_MAX-image.image_size)throw std::runtime_error("Runtime image capture requires a complete current-EXE snapshot");
    const auto started=GetTickCount64();
    auto require=[](bool ok){if(!ok)throw std::runtime_error("Runtime image capture failed bounds or stable-read checks");};
    IMAGE_DOS_HEADER dos{};require(local_copy(base,&dos,sizeof(dos)));
    require(dos.e_magic==IMAGE_DOS_SIGNATURE&&dos.e_lfanew>=LONG(sizeof(dos))
        &&uint64_t(dos.e_lfanew)+sizeof(IMAGE_NT_HEADERS64)<=image.image_size);
    const auto nt_at=uint32_t(dos.e_lfanew);
    IMAGE_NT_HEADERS64 nt{};require(local_copy(base+nt_at,&nt,sizeof(nt)));
    require(nt.Signature==IMAGE_NT_SIGNATURE&&nt.FileHeader.Machine==IMAGE_FILE_MACHINE_AMD64
        &&nt.OptionalHeader.Magic==IMAGE_NT_OPTIONAL_HDR64_MAGIC
        &&nt.FileHeader.SizeOfOptionalHeader>=sizeof(IMAGE_OPTIONAL_HEADER64)
        &&nt.FileHeader.NumberOfSections&&nt.FileHeader.NumberOfSections<=96
        &&nt.OptionalHeader.SizeOfImage==image.image_size);
    const uint64_t table=uint64_t(nt_at)+4+sizeof(IMAGE_FILE_HEADER)+nt.FileHeader.SizeOfOptionalHeader;
    const auto header_size=nt.OptionalHeader.SizeOfHeaders;
    require(header_size<=image.image_size&&header_size<=1024u*1024u
        &&table+uint64_t(nt.FileHeader.NumberOfSections)*sizeof(IMAGE_SECTION_HEADER)<=header_size);
    std::vector<uint8_t> headers(header_size),data(image.image_size),again(65536);
    require(local_copy(base,headers.data(),headers.size()));
    require(!std::memcmp(headers.data(),&dos,sizeof(dos))&&!std::memcmp(headers.data()+nt_at,&nt,sizeof(nt)));
    std::memcpy(data.data(),headers.data(),headers.size());
    struct Span {uint32_t rva,size;};std::vector<Span> spans;
    for(uint32_t i=0;i<nt.FileHeader.NumberOfSections;++i) {
        const auto at=size_t(table+i*sizeof(IMAGE_SECTION_HEADER));
        IMAGE_SECTION_HEADER section{};std::memcpy(&section,headers.data()+at,sizeof(section));
        const uint32_t size=section.Misc.VirtualSize,rva=section.VirtualAddress;
        require(!size||(rva>=header_size&&rva<=image.image_size&&size<=image.image_size-rva));
        if(size) {
            for(const auto& span:spans)require(uint64_t(rva)+size<=span.rva||uint64_t(span.rva)+span.size<=rva);
            spans.push_back({rva,size});
        }
        const bool captured=size&&(section.Characteristics&IMAGE_SCN_MEM_READ)&&!(section.Characteristics&IMAGE_SCN_MEM_WRITE);
        section.PointerToRawData=captured?rva:0;section.SizeOfRawData=captured?size:0;
        std::memcpy(data.data()+at,&section,sizeof(section));
        if(!captured)continue;
        for(uint32_t copied=0;copied<size;) {
            const auto count=std::min<uint32_t>(uint32_t(again.size()),size-copied),offset=rva+copied;
            require(GetTickCount64()-started<10000&&local_copy(base+offset,data.data()+offset,count)
                &&local_copy(base+offset,again.data(),count)&&!std::memcmp(data.data()+offset,again.data(),count));
            if(section.Characteristics&IMAGE_SCN_MEM_EXECUTE) {
                uint32_t checked=0;
                for(const auto& region:image.regions) {
                    const auto cursor=uint64_t(offset)+checked;
                    if(cursor<region.rva||cursor>=uint64_t(region.rva)+region.bytes.size())continue;
                    const auto available=std::min<size_t>(count-checked,region.bytes.size()-size_t(cursor-region.rva));
                    require(!std::memcmp(data.data()+offset+checked,region.bytes.data()+size_t(cursor-region.rva),available));
                    checked+=uint32_t(available);if(checked==count)break;
                }
                require(checked==count);
            }
            copied+=count;
        }
    }
    // Recheck the entire original header before publishing a reconstructed one.
    std::vector<uint8_t> header_again(header_size);
    require(local_copy(base,header_again.data(),header_again.size())&&header_again==headers);
    nt.OptionalHeader.ImageBase=base;nt.OptionalHeader.CheckSum=0;
    nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_SECURITY]={};
    std::memcpy(data.data()+nt_at,&nt,sizeof(nt));
    HMODULE self=nullptr;
    require(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(&capture_runtime_image),&self)!=0);
    wchar_t path[32768]{};const auto length=GetModuleFileNameW(self,path,32768);
    require(length&&length<32768);
    std::wstring destination(path,length);const auto slash=destination.find_last_of(L"\\/");require(slash!=std::wstring::npos);
    destination.resize(slash+1);destination+=L"runtime-"+std::to_wstring(pid)+L"-"+std::to_wstring(nonce)+L".exe";
    struct File {
        HANDLE handle=INVALID_HANDLE_VALUE;std::wstring path;bool complete=false;
        ~File(){if(handle!=INVALID_HANDLE_VALUE){CloseHandle(handle);if(!complete)DeleteFileW(path.c_str());}}
    } file;
    file.path=destination;file.handle=CreateFileW(destination.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file.handle==INVALID_HANDLE_VALUE)throw std::runtime_error("Cannot create unique runtime capture in component directory");
    for(size_t offset=0;offset<data.size();) {
        const auto count=DWORD(std::min<size_t>(65536,data.size()-offset));DWORD written=0;
        require(GetTickCount64()-started<10000&&WriteFile(file.handle,data.data()+offset,count,&written,nullptr)&&written==count);
        offset+=count;
    }
    require(FlushFileBuffers(file.handle)!=0);file.complete=true;
}
