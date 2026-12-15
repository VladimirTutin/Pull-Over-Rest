#include <windows.h>
#include <cassert>
#include <stdlib.h>
int main(){ _set_error_mode(_OUT_TO_STDERR);
    // This temporary flag belongs only to the simulator copy of the plugin.
    if(!GetEnvironmentVariableA("CR_PUBLIC",nullptr,0)){
        HANDLE flag=CreateFileW(L"PullOverRest.dev",GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_DELETE,
            nullptr,CREATE_NEW,FILE_ATTRIBUTE_TEMPORARY|FILE_FLAG_DELETE_ON_CLOSE,nullptr);
        assert(flag!=INVALID_HANDLE_VALUE);
    }
    assert(LoadLibraryW(L"PullOverRest.asi"));
    auto start=(void(*)())GetProcAddress(GetModuleHandleW(L"ViceHook.dll"),"simulate");
    assert(start);start();return 1;
}
