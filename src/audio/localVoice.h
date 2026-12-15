#pragma once
#include <windows.h>
#include <shellapi.h>
#include <mmsystem.h>
#include <atomic>
#include <string>
#include <vector>
#include <iterator>
#include <cstdint>
#pragma comment(lib,"shell32.lib")
#pragma comment(lib,"winmm.lib")
#pragma comment(lib,"userenv.lib")
#pragma comment(lib,"ws2_32.lib")
#pragma comment(lib,"bcrypt.lib")
#pragma comment(lib,"ntdll.lib")
#pragma comment(lib,"advapi32.lib")
#pragma comment(lib,"ole32.lib")
extern "C" int cr_decode(const unsigned char*,size_t,short*,size_t);

namespace localVoice {
struct Source { uint64_t offset; DWORD bytes, frames; uint64_t fingerprint; };
struct Cue { const wchar_t* name; int first, second; };
#include "voiceManifest.h"
using Buffer=std::vector<unsigned char>;
inline Buffer audio[std::size(cues)];
inline std::atomic<int> status{-1}; // -1 pending, -2 missing archive, otherwise ready count
inline std::wstring gameFolder(){
    int count=0;
    auto args=CommandLineToArgvW(GetCommandLineW(),&count);
    std::wstring path;
    if(args){
        for(int i=0;i<count;++i){
            std::wstring arg(args[i]);
            auto base=arg.find_last_of(L"\\/");
            if(!_wcsicmp(arg.c_str()+ (base==arg.npos?0:base+1),L"game_scarlett_master.exe")){
                path=arg.substr(0,base==arg.npos?0:base+1);
                break;
            }
        }
        LocalFree(args);
    }
    return path;
}
inline std::wstring archivePath(){
    return gameFolder()+L"pack\\story000\\story000.rpf";
}
struct Archive { HANDLE h; ~Archive(){if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);} };
inline int load(const wchar_t* path){
    Archive f{CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                          nullptr,OPEN_EXISTING,FILE_FLAG_RANDOM_ACCESS,nullptr)};
    if(f.h==INVALID_HANDLE_VALUE)return -2;
    std::vector<short> pcm[std::size(sources)];
    for(size_t i=0;i<std::size(sources);++i){
        auto& s=sources[i];
        LARGE_INTEGER pos{}; pos.QuadPart=s.offset;
        Buffer raw(s.bytes); DWORD got=0;
        if(!SetFilePointerEx(f.h,pos,nullptr,FILE_BEGIN)||
           !ReadFile(f.h,raw.data(),s.bytes,&got,nullptr)||got!=s.bytes)continue;
        uint64_t check=14695981039346656037ULL;
        for(auto b:raw)check=(check^b)*1099511628211ULL;
        if(check!=s.fingerprint)continue;
        pcm[i].resize(s.frames);
        if(!cr_decode(raw.data(),raw.size(),pcm[i].data(),s.frames))pcm[i].clear();
    }
    int count=0;
    for(size_t i=0;i<std::size(cues);++i){
        auto& c=cues[i]; auto& a=pcm[c.first];
        if(a.empty()||(c.second>=0&&pcm[c.second].empty()))continue;
        DWORD bytes=DWORD(2*(a.size()+(c.second<0?0:12000+pcm[c.second].size())));
        DWORD header[]={0x46464952,36+bytes,0x45564157,0x20746d66,16,0x10001,
                        48000,96000,0x100002,0x61746164,bytes};
        auto& wav=audio[i]; wav.assign(44+bytes,0);
        memcpy(wav.data(),header,44);
        memcpy(wav.data()+44,a.data(),a.size()*2);
        if(c.second>=0){
            auto& b=pcm[c.second];
            memcpy(wav.data()+44+2*(a.size()+12000),b.data(),b.size()*2);
        }
        ++count;
    }
    return count;
}
// Keep the DLL and its WAV buffers alive through decoding and synchronous playback.
inline DWORD WINAPI worker(void* arg){
    HMODULE module=nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&status),&module);
    if(!arg){
        try {status=load(archivePath().c_str());} catch(...){status=-2;}
    }else{
        PlaySoundW(static_cast<LPCWSTR>(arg),nullptr,SND_MEMORY|SND_SYNC|SND_NODEFAULT|SND_NOSTOP);
    }
    FreeLibraryAndExitThread(module,0);
}
inline bool launch(void* data){
    HMODULE module=nullptr;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,reinterpret_cast<LPCWSTR>(&status),&module))return false;
    HANDLE thread=CreateThread(nullptr,0,worker,data,0,nullptr);
    if(!thread){FreeLibrary(module);return false;}
    CloseHandle(thread);return true;
}
inline void start(){
    static bool started=false;
    if(!started){started=true;if(!launch(nullptr))status=-2;}
}
inline bool play(const wchar_t* name){
    if(status<=0)return false;
    for(size_t i=0;i<std::size(cues);++i)
        if(!wcscmp(cues[i].name,name)&&!audio[i].empty())return launch(audio[i].data());
    return false;
}
}
