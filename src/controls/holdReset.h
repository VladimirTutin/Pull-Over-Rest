#pragma once
// The HUD can retain partial progress if JUST_RELEASED is missed or consumed.
// Track the level independently for each handle, including hidden choices.
struct HoldReset {
    bool down=false;
    bool update(int handle,unsigned control,int ms){
        bool edge=nativeExists(0x62C7BE19AF06BFDAull)&&PAD::IS_CONTROL_JUST_RELEASED(0,control);
        bool pressed=!edge&&((nativeExists(0x6A8DA5B50C5DE432ull)&&PAD::IS_CONTROL_PRESSED(0,control))||
                             (nativeExists(0xFF799680DE19F1DCull)&&HUD::_UI_PROMPT_IS_PRESSED(handle)));
        bool reset=edge||(down&&!pressed);
        down=pressed;
        if(!reset)return false;
        // Switch modes first so the native timed mode cannot reuse its old fill.
        if(nativeExists(0x66888BE43399A986ull))HUD::_UI_PROMPT_SET_STANDARD_MODE(handle,0);
        vh::invoke<void>(0x8790E747CED66069ull,handle,ms);
        return true;
    }
};
