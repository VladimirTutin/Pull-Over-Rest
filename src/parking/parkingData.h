#pragma once
#include "parking.h"
#include "../audio/localVoice.h"
extern "C" int cr_rows(const unsigned char*,Row*);
namespace parkingData {
static_assert(sizeof(Row)==36 && sizeof(Stripe)==20);
inline const char* mode(){return rows.empty()?"Live only":paintBays.empty()?"Standard":"Enhanced";}
inline bool standard(const std::wstring& path){
    localVoice::Archive f{CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                             nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr)};
    LARGE_INTEGER offset{};offset.QuadPart=76151844864LL;
    if(f.h==INVALID_HANDLE_VALUE||!SetFilePointerEx(f.h,offset,nullptr,FILE_BEGIN))return false;
    std::vector<unsigned char> bytes(445010);
    DWORD got=0;
    if(!ReadFile(f.h,bytes.data(),DWORD(bytes.size()),&got,nullptr)||got!=bytes.size())return false;
    std::vector<Row> parsed(9434);
    if(cr_rows(bytes.data(),parsed.data())!=9434)return false;
    rows.swap(parsed);return true;
}
struct Header {char magic[8];uint32_t build,count;uint64_t check;};
struct Entry {Stripe left,right;uint32_t parallel;};
static_assert(sizeof(Header)==24 && sizeof(Entry)==44);
inline bool valid(const Stripe& s){
    float len=std::hypot(s.dx,s.dy);
    return std::abs(s.x)<20000 && std::abs(s.y)<20000 && std::abs(s.z)<3000 && len>.9f && len<4;
}
inline bool enhanced(const std::wstring& path){
    localVoice::Archive f{CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,
                             nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr)};
    Header h{};DWORD got=0;LARGE_INTEGER len{};
    if(f.h==INVALID_HANDLE_VALUE||!GetFileSizeEx(f.h,&len)||
       !ReadFile(f.h,&h,sizeof h,&got,nullptr)||got!=sizeof h||memcmp(h.magic,"CRPAINT1",8)||
       h.build!=0x6af783d4||!h.count||h.count>40000||
       len.QuadPart!=LONGLONG(sizeof h+sizeof(Entry)*h.count))return false;
    std::vector<Entry> raw(h.count);
    DWORD size=DWORD(sizeof(Entry)*h.count);
    if(!ReadFile(f.h,raw.data(),size,&got,nullptr)||got!=size)return false;
    uint64_t check=14695981039346656037ULL;
    auto data=reinterpret_cast<const unsigned char*>(raw.data());
    for(DWORD i=0;i<size;++i)check=(check^data[i])*1099511628211ULL;
    if(check!=h.check)return false;
    std::vector<PaintedBay> bays;bays.reserve(h.count);
    for(auto& e:raw){
        if(!valid(e.left)||!valid(e.right)||e.parallel>1)return false;
        bays.push_back({e.left,e.right,e.parallel!=0});
    }
    paintBays.swap(bays);paintIndex.rebuild();return true;
}
inline const char* start(HMODULE module){
    rows.clear();paintBays.clear();paintIndex.rebuild();
    if(!standard(localVoice::gameFolder()+L"levels.rpf"))return "Live only (map missing or unsupported)";
    wchar_t path[MAX_PATH]{};
    DWORD n=GetModuleFileNameW(module,path,MAX_PATH);
    if(n && n<MAX_PATH){
        std::wstring file(path);
        file.resize(file.find_last_of(L"\\/")+1);
        file+=L"PullOverRestPaint.bin";
        if(GetFileAttributesW(file.c_str())!=INVALID_FILE_ATTRIBUTES&&!enhanced(file))
            return "Standard (invalid supplement ignored)";
    }
    return mode();
}
}
