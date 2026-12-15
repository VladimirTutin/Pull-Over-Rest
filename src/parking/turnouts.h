#pragma once
#include <cstdio>
#include <cwchar>
#include <cmath>
#include <vector>
#include "parking.h"
struct Turnouts {
    struct Point {float x,y,z;};
    std::vector<Point> spots;
    wchar_t file[MAX_PATH]{};
    static bool clear(const Reading& s){
        return s.parking.area==Unmapped&&s.parking.distance>=5.f&&
            s.mask==0&&s.nearMask==0&&s.farMask==0;
    }
    size_t find(const Reading& s)const{
        size_t best=spots.size();
        float distance=6.f;
        for(size_t i=0;i<spots.size();++i){
            const auto& p=spots[i];
            if(std::abs(p.x-s.x)>distance||std::abs(p.y-s.y)>distance)continue;
            float d=std::hypot(p.x-s.x,p.y-s.y);
            if(d<=distance&&std::abs(p.z-s.z)<=.85f){distance=d;best=i;}
        }
        return best;
    }
    void apply(Reading& s)const{
        if(clear(s)&&find(s)<spots.size())s.parking.area=Confirmed;
    }
    bool load(const wchar_t* path){
        if(wcslen(path)>=MAX_PATH-5)return false;
        wcscpy_s(file,path);
        spots.clear();
        FILE* f=nullptr;
        if(_wfopen_s(&f,file,L"rb"))return GetFileAttributesW(file)==INVALID_FILE_ATTRIBUTES&&GetLastError()==ERROR_FILE_NOT_FOUND;
        char line[128];
        while(fgets(line,sizeof(line),f)){
            Point p{};char extra=0;
            if(sscanf_s(line,"%f %f %f %c",&p.x,&p.y,&p.z,&extra,1u)!=3||
               !std::isfinite(p.x+p.y+p.z)){fclose(f);spots.clear();return false;}
            spots.push_back(p);
        }
        bool ok=!ferror(f);fclose(f);if(!ok)spots.clear();
        return ok;
    }
    bool save()const{
        wchar_t tmp[MAX_PATH]{};
        if(!*file||swprintf_s(tmp,L"%ls.tmp",file)<0)return false;
        FILE* f=nullptr;
        if(_wfopen_s(&f,tmp,L"wb"))return false;
        bool ok=true;
        for(size_t i=0;i<spots.size();++i){
            auto p=spots[i];
            if(fprintf(f,"%.9g %.9g %.9g\n",p.x,p.y,p.z)<0)ok=false;
        }
        if(fclose(f)!=0||!ok)return false;
        return MoveFileExW(tmp,file,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
    }
    const char* toggle(const Reading& s,State state){
        size_t i=find(s);
        Turnouts next=*this;
        if(i<spots.size()&&state==LocalBay){
            next.spots[i]=next.spots.back();
            next.spots.pop_back();
        }else if(i==spots.size()&&state==NoBay&&clear(s)){
            next.spots.push_back({s.x,s.y,s.z});
        }else return "Pull Over & Rest turnout unchanged / unsuitable or not settled";
        if(!next.save())return "Pull Over & Rest turnout write failed";
        spots.swap(next.spots);
        return state==NoBay?"Pull Over & Rest turnout saved":"Pull Over & Rest turnout removed";
    }
};
