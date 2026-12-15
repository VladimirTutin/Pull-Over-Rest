#pragma once
// Read-only checks for this fork's HUD object table. Release through HUD natives only.
namespace cleanup {
using Address=uintptr_t;
struct Pool {
    Address rows;
    unsigned stride,count,used,padding;
    Address alloc,freeList,flags;
    unsigned mask;
    bool valid()const{return rows&&flags&&stride==32&&count==1850&&mask==0xffffffu;}
};
static_assert(offsetof(Pool,flags)==0x28);
struct Mark {
    unsigned label,control,count,hold;
    bool rest()const{
        return label==0x36118290&&(control==0x2006d||control==0x200fb||control==0x20216)&&count==1&&hold==800;
    }
};
inline unsigned handle(unsigned i,unsigned flags){return (i<<8)|((flags>>24)&127u);}
template<class T> bool read(Address at,T& out){
    SIZE_T got=0;
    return at&&ReadProcessMemory(GetCurrentProcess(),(void*)at,&out,sizeof(out),&got)&&got==sizeof(out);
}
inline bool inspect(Address image,const Pool& p,unsigned id,Address& obj,Mark& m){
    unsigned i=id>>8,flag=0;
    Address vt=0,mode=0;
    m={};
    if(!id||i>=p.count||!read(p.flags+i*4,flag)||(flag&p.mask)!=p.mask||handle(i,flag)!=id||
       !read(p.rows+i*p.stride+24,obj)||!obj||!read(obj,vt)||vt!=image+0x619fa10||
       !read(obj+0xb60,m.label)||!read(obj+0x30,m.control)||!read(obj+0x40,m.count))return false;
    if(m.label==0x36118290&&read(obj+0xc40,mode)&&mode&&read(mode,vt)&&vt==image+0x61a5200)
        read(mode+0x38,m.hold);
    return true;
}
#ifndef HUD_TEST
inline Pool pool{};
inline Address image=0;
// Only touch the small resolved string of a newly allocated, unpublished
// CarRest action. Keep its original localization key for ownership checks.
inline bool hourText(int id,int index,bool install){
    Address obj=0;Mark m{};hours::Text text{};
    if(!image||index<0||index>=3||!inspect(image,pool,id,obj,m)||
       m.label!=unsigned(DurationActions::labels[index])||m.count!=1||
       !read(obj+0xb50,text))return false;
    if(install){
        if(!hours::expand(text,index))return false;
        MEMORY_BASIC_INFORMATION page{};
        auto dest=reinterpret_cast<void*>(obj+0xb50);
        if(!VirtualQuery(dest,&page,sizeof(page))||page.State!=MEM_COMMIT||page.Protect!=PAGE_READWRITE||
           obj+0xb60>Address(page.BaseAddress)+page.RegionSize)return false;
        std::memcpy(dest,&text,sizeof(text));
        if(!read(obj+0xb50,text))return false;
    }
    auto n=std::strlen(hours::names[index]);
    return text.tag==(0x80u|n)&&!std::memcmp(text.value,hours::names[index],n+1);
}
inline int state(int id){
    if(!image)return -1;
    Address obj=0;Mark m{};unsigned char flags=0;
    if(!inspect(image,pool,id,obj,m)||!read(obj+0xc7c,flags))return 0;
    return flags;
}
inline void keyName(int slot,char (&name)[64]){
    sprintf_s(name,"CarRestHUD_%lu_%d",GetCurrentProcessId(),slot);
}
// Process-local ownership survives ViceHook unloading the ASI. A stale slot
// cannot authorize deletion without the same generation, object and label.
inline void remember(int slot,int id){
    if(!image)return;
    char name[64];keyName(slot,name);
    Address obj=0;Mark m{};
    if(!id||!inspect(image,pool,id,obj,m)){SetEnvironmentVariableA(name,nullptr);return;}
    char value[80];sprintf_s(value,"%x %llx %x %x",unsigned(id),obj,m.label,m.control);
    SetEnvironmentVariableA(name,value);
}
inline void removeOwned(int id){
    if(HUD::_UI_PROMPT_IS_VALID(id)){
        HUD::_UI_PROMPT_SET_VISIBLE(id,FALSE);
        HUD::_UI_PROMPT_SET_ENABLED(id,FALSE);
        HUD::_UI_PROMPT_DELETE(id);
        logLine(HUD::_UI_PROMPT_IS_VALID(id)?"Pull Over & Rest reload removal pending":"Pull Over & Rest reload prompt released");
    }
}
inline void recover(){
    if(!RestAction::supported())return;
    Address base=Address(GetModuleHandleW(L"larp-image-b99f876b74d4a77f.dll")),ptr=0;
    if(!base||!read(base+0x98f84a0,ptr)||!read(ptr,pool)||!pool.valid())return;
    image=base;
    for(int slot=0;slot<7;slot++){
        char name[64],value[80]{};keyName(slot,name);
        DWORD len=GetEnvironmentVariableA(name,value,sizeof(value));
        unsigned id=0,label=0,control=0;Address saved=0,obj=0;Mark m{};
        if(len&&len<sizeof(value)&&sscanf_s(value,"%x %llx %x %x",&id,&saved,&label,&control)==4&&
           inspect(base,pool,id,obj,m)&&obj==saved&&m.control==control&&m.label==label&&
           (slot==0?m.rest():DurationActions::known(label)))removeOwned(int(id));
        if(len)SetEnvironmentVariableA(name,nullptr);
    }
}
#endif
}
