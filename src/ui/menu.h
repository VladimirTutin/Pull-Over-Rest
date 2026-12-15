struct RestMenu {
    bool open=false,ready=false,confirm=false,diagnostics=false;
    DWORD holding=0;
    ULONGLONG since=0;
    int choice=0;
    void close(){open=confirm=false;holding=0;choice=0;}
    bool input(DWORD k,bool repeat,bool up){
        if(up){if(k==holding)holding=0;return open;}
        if(repeat)return open;
        if(k=='K'&&ctrlDown){diagnostics=!diagnostics;close();return true;}
        if(open){
            if(k==VK_BACK||k==VK_ESCAPE)close();
            return true;
        }
        if(ready&&!holding&&!ctrlDown&&!shiftDown&&((k=='E'&&!restPrompt.id)||k=='K')){
            holding=k;since=GetTickCount64();return true;
        }
        return false;
    }
} menu;
