#pragma once
#include <windows.h>
#include <cstdio>
#include <cwchar>

inline bool verifyProcess(HANDLE process){
    wchar_t expected[32768]{},actual[32768]{};
    DWORD size=GetEnvironmentVariableW(L"VODKA_EXE",expected,32768);
    const auto name=wcsrchr(expected,L'\\');
    if(!size||size>=32768||!name||_wcsicmp(name+1,L"vodka.exe")){
        fputs("Set VODKA_EXE to the full path of vodka.exe.\n",stderr);
        return false;
    }
    DWORD length=32768;
    if(!process||!QueryFullProcessImageNameW(process,0,actual,&length)||_wcsicmp(actual,expected)){
        fputs("Cannot verify this process against VODKA_EXE.\n",stderr);
        return false;
    }
    return true;
}
