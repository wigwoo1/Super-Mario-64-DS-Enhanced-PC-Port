#include "ntr/achievements.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

static std::string read_text(const std::wstring &path) {
    FILE *file=nullptr;
    if(_wfopen_s(&file,path.c_str(),L"rb"))return {};
    char buffer[256]{};const auto count=std::fread(buffer,1,sizeof(buffer),file);
    std::fclose(file);return std::string(buffer,count);
}

int main() {
    wchar_t path[MAX_PATH];
    if(!GetCurrentDirectoryW(MAX_PATH,path))return 1;
    const auto dir=std::wstring(path)+L"\\achievement-smoke-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64());
    if(!CreateDirectoryW(dir.c_str(),nullptr) || !SetEnvironmentVariableW(L"SM64DS_PC_SAVE_DIRECTORY",dir.c_str()))return 2;
    const auto file=dir+L"\\achievements-v1.txt";
    ntr::achievement_star_credit(1,2);
    if(GetFileAttributesW(file.c_str())!=INVALID_FILE_ATTRIBUTES)return 3;
    ntr::achievement_star_credit(0,1);
    const std::string expected="SM64PC_ACHIEVEMENTS_1\n91455\n";
    if(read_text(file)!=expected)return 4;
    if(ntr::achievement_banner_phase(1,false,true)!=0)return 5;
    if(ntr::achievement_banner_phase(1,true,true)!=1 || ntr::achievement_banner_phase(1,true,true)!=1)return 6;
    unsigned phase=0;
    for(unsigned tick=2;tick<=12;++tick)phase=ntr::achievement_banner_phase(tick,true,true);
    if(phase!=12)return 7;
    for(const auto size: {std::pair<unsigned,unsigned>{256,192},{1280,720},{3840,2160}}) {
        std::vector<uint32_t> rgba(size_t(size.first)*size.second,0);
        ntr::achievement_draw_banner(rgba.data(),size.first,size.second,phase);
        if(std::none_of(rgba.begin(),rgba.end(),[](uint32_t p){return (p>>24)==255;}))return 8;
        if(rgba.front()!=0 || rgba.back()!=0)return 9;
    }
    if(ntr::achievement_banner_phase(13,true,false)!=0)return 10;
    ntr::achievement_star_credit(0,1);
    if(read_text(file)!=expected || ntr::achievement_banner_phase(14,true,true)!=0)return 11;
    // A malformed existing store must be preserved instead of silently reset.
    FILE *bad=nullptr;
    if(_wfopen_s(&bad,file.c_str(),L"wb"))return 12;
    std::fputs("invalid version\n",bad);std::fclose(bad);
    ntr::achievement_star_credit(0,1);
    if(read_text(file)!="invalid version\n" || ntr::achievement_banner_phase(15,true,true)!=0)return 13;
    DeleteFileW(file.c_str());DeleteFileW((file+L".lock").c_str());RemoveDirectoryW(dir.c_str());
    std::puts("PASS local first-star award, separate persistent store, duplicate suppression, safe banner timing, native/720p/4K drawing and disabled popup");
}
