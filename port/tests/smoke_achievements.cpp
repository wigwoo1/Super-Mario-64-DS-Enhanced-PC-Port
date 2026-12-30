#include "ntr/achievements.h"
#include <algorithm>
#include <array>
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
    ntr::achievement_star_credit(0,8);
    ntr::achievement_star_credit(12,12);
    ntr::achievement_star_credit(12,11);
    ntr::achievement_star_credit(149,151);
    if(GetFileAttributesW(file.c_str())!=INVALID_FILE_ATTRIBUTES)return 3;
    ntr::achievement_star_credit(0,1);
    std::string expected="SM64PC_ACHIEVEMENTS_1\n91455\n";
    if(read_text(file)!=expected)return 4;

    // Persist each award once, including when several are still waiting to display.
    constexpr std::array<unsigned,7> thresholds{1,8,12,30,50,80,150};
    for(unsigned index=1;index<thresholds.size();++index) {
        const unsigned count=thresholds[index];
        ntr::achievement_star_credit(count-1,count);
        expected+=std::to_string(91455+index)+"\n";
        if(read_text(file)!=expected)return 5;
        ntr::achievement_star_credit(count-1,count);
        if(read_text(file)!=expected)return 6;
    }

    uint64_t tick=1;
    std::vector<uint32_t> previous_banner;
    size_t native_first_top=0;
    for(unsigned index=0;index<thresholds.size();++index) {
        const unsigned award=91455+index;
        if(ntr::achievement_banner_phase(tick,false,true)!=0)return 7;
        if(ntr::achievement_banner_phase(tick,true,true)!=1 || ntr::achievement_banner_id()!=award)return 8;
        if(ntr::achievement_banner_phase(tick,true,true)!=1)return 9;
        unsigned phase=0;
        for(unsigned age=2;age<=12;++age)phase=ntr::achievement_banner_phase(++tick,true,true);
        if(phase!=12)return 10;
        for(const auto size: {std::pair<unsigned,unsigned>{256,192},{1280,720},{3840,2160}}) {
            std::vector<uint32_t> rgba(size_t(size.first)*size.second,0);
            ntr::achievement_draw_banner(rgba.data(),size.first,size.second,phase);
            if(std::none_of(rgba.begin(),rgba.end(),[](uint32_t p){return (p>>24)==255;}))return 11;
            if(rgba.front()!=0 || rgba.back()!=0)return 12;
            if(size.first==256) {
                const auto visible=std::find_if(rgba.begin(),rgba.end(),[](uint32_t p){return (p>>24)==255;});
                const size_t top=static_cast<size_t>(visible-rgba.begin())/size.first;
                if(index==0)native_first_top=top;
                // The longest reference title needs a second readable line at
                // the DS raster size. Its expanded panel starts higher.
                if(index==thresholds.size()-1 && top>=native_first_top)return 27;
            }
            if(size.first==1280) {
                if(rgba==previous_banner)return 13;
                previous_banner=std::move(rgba);
            }
        }
        // Dialogues/menus suppress and pause visual advancement. Repeated
        // render calls for the same simulation tick cannot shorten the banner.
        for(unsigned pause=0;pause<5;++pause)
            if(ntr::achievement_banner_phase(++tick,false,true)!=0)return 14;
        for(unsigned age=13;age<=240;++age) {
            phase=ntr::achievement_banner_phase(++tick,true,true);
            if(phase!=std::min({age,241-age,12u}) || ntr::achievement_banner_id()!=award)return 15;
            if(ntr::achievement_banner_phase(tick,true,true)!=phase)return 16;
        }
        if(ntr::achievement_banner_phase(++tick,true,true)!=0 || ntr::achievement_banner_id()!=0)return 17;
        if(ntr::achievement_banner_phase(tick,true,true)!=0)return 18;
        ++tick;
    }
    ntr::achievement_star_credit(0,1);
    if(read_text(file)!=expected || ntr::achievement_banner_phase(tick,true,true)!=0)return 19;

    // Disabling notifications discards pending banners without discarding awards.
    const auto silent_dir=dir+L"-silent";
    if(!CreateDirectoryW(silent_dir.c_str(),nullptr) || !SetEnvironmentVariableW(L"SM64DS_PC_SAVE_DIRECTORY",silent_dir.c_str()))return 20;
    const auto silent_file=silent_dir+L"\\achievements-v1.txt";
    ntr::achievement_star_credit(7,8);
    ntr::achievement_star_credit(11,12);
    const std::string silent_expected="SM64PC_ACHIEVEMENTS_1\n91456\n91457\n";
    if(read_text(silent_file)!=silent_expected || ntr::achievement_banner_phase(++tick,true,false)!=0)return 21;
    if(ntr::achievement_banner_phase(++tick,true,true)!=0 || read_text(silent_file)!=silent_expected)return 22;
    ntr::achievement_star_credit(7,8);
    if(ntr::achievement_banner_phase(++tick,true,true)!=0)return 23;
    DeleteFileW(silent_file.c_str());DeleteFileW((silent_file+L".lock").c_str());RemoveDirectoryW(silent_dir.c_str());
    if(!SetEnvironmentVariableW(L"SM64DS_PC_SAVE_DIRECTORY",dir.c_str()))return 24;
    // A malformed existing store must be preserved instead of silently reset.
    FILE *bad=nullptr;
    if(_wfopen_s(&bad,file.c_str(),L"wb"))return 25;
    std::fputs("invalid version\n",bad);std::fclose(bad);
    ntr::achievement_star_credit(0,1);
    if(read_text(file)!="invalid version\n" || ntr::achievement_banner_phase(++tick,true,true)!=0)return 26;
    DeleteFileW(file.c_str());DeleteFileW((file+L".lock").c_str());RemoveDirectoryW(dir.c_str());
    std::puts("PASS seven local Star milestones, persistent store, ordered distinct banners, duplicate suppression, safe banner timing, native/720p/4K drawing and disabled popups");
}
