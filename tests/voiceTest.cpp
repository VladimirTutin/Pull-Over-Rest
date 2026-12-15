#include "../src/audio/localVoice.h"
#include <cstdio>
int wmain(int argc,wchar_t** argv){
    if(argc!=3)return 1;
    auto t=GetTickCount64();
    localVoice::start();
    while(localVoice::status==-1&&GetTickCount64()-t<15000)Sleep(5);
    printf("%d ready in %llu ms\n",localVoice::status.load(),GetTickCount64()-t);
    if(localVoice::status!=16)return 2;
    for(size_t i=0;i<std::size(localVoice::cues);++i){
        auto path=std::wstring(argv[2])+L"\\"+localVoice::cues[i].name+L".wav";
        FILE* f=nullptr;
        if(_wfopen_s(&f,path.c_str(),L"rb"))return 3;
        auto& wav=localVoice::audio[i]; localVoice::Buffer ref(wav.size());
        bool same=fread(ref.data(),1,ref.size(),f)==ref.size()&&fgetc(f)==EOF&&ref==wav;
        fclose(f);printf("%ls %s\n",localVoice::cues[i].name,same?"identical":"DIFF");
        if(!same)return 4;
    }
    if(GetEnvironmentVariableW(L"CR_TEST_PLAYBACK",nullptr,0)){
        if(!PlaySoundW(reinterpret_cast<LPCWSTR>(localVoice::audio[0].data()),nullptr,
                       SND_MEMORY|SND_SYNC|SND_NODEFAULT|SND_NOSTOP))return 5;
        puts("PASS: WinMM played JasonNap from memory");
    }
    return 0;
}

