#include "ntr/achievements.h"

#include <algorithm>
#include <climits>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <sstream>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace ntr {
namespace {

constexpr unsigned first_star_id=91455;
constexpr unsigned slide_ticks=12, display_ticks=240;
constexpr char store_header[]="SM64PC_ACHIEVEMENTS_1";
bool pending_banner=false;
unsigned banner_age=0;
uint64_t last_banner_tick=~uint64_t(0);

struct FileHandle {
    HANDLE handle=INVALID_HANDLE_VALUE;
    ~FileHandle(){if(handle!=INVALID_HANDLE_VALUE)CloseHandle(handle);}
};

bool profile_directory(std::wstring &out) {
    wchar_t directory[1024];
    DWORD length=GetEnvironmentVariableW(L"SM64DS_PC_SAVE_DIRECTORY",directory,1024);
    if(length>=1024)return false;
    if(!length) {
        length=GetModuleFileNameW(nullptr,directory,1024);
        if(!length || length>=1024)return false;
        out.assign(directory,length);
        const auto slash=out.find_last_of(L"\\/");
        if(slash==std::wstring::npos)return false;
        out.resize(slash);out+=L"\\saves";
    } else out.assign(directory,length);
    if(!CreateDirectoryW(out.c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS)return false;
    const DWORD attributes=GetFileAttributesW(out.c_str());
    return attributes!=INVALID_FILE_ATTRIBUTES && (attributes&FILE_ATTRIBUTE_DIRECTORY);
}

bool read_unlocks(const std::wstring &path,std::vector<unsigned> &ids) {
    FileHandle file{CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,
                              OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr)};
    if(file.handle==INVALID_HANDLE_VALUE)return GetLastError()==ERROR_FILE_NOT_FOUND;
    LARGE_INTEGER size{};
    if(!GetFileSizeEx(file.handle,&size) || size.QuadPart<=0 || size.QuadPart>65536)return false;
    std::string content(static_cast<size_t>(size.QuadPart),'\0');
    DWORD read=0;
    if(!ReadFile(file.handle,content.data(),static_cast<DWORD>(content.size()),&read,nullptr) || read!=content.size())return false;
    std::istringstream input(content);
    std::string line;
    if(!std::getline(input,line) || line!=store_header)return false;
    while(std::getline(input,line)) {
        if(line.empty() || line.find_first_not_of("0123456789")!=std::string::npos)return false;
        unsigned id=0;
        for(char ch:line) {
            if(id>(UINT_MAX-unsigned(ch-'0'))/10)return false;
            id=id*10+unsigned(ch-'0');
        }
        if(!id || std::find(ids.begin(),ids.end(),id)!=ids.end())return false;
        ids.push_back(id);
    }
    return true;
}

enum class Award { New, Already, Failed };
Award persist_unlock(unsigned id) {
    std::wstring directory;
    if(!profile_directory(directory))return Award::Failed;
    const auto path=directory+L"\\achievements-v1.txt";
    const auto temporary=path+L".tmp";
    // Use the same locking pattern as native saves, with a separate lock and
    // file. Another process cannot lose an award by overwriting this store.
    FileHandle lock{CreateFileW((path+L".lock").c_str(),GENERIC_READ|GENERIC_WRITE,0,
                              nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr)};
    if(lock.handle==INVALID_HANDLE_VALUE)return Award::Failed;
    std::vector<unsigned> ids;
    if(!read_unlocks(path,ids))return Award::Failed;
    if(std::find(ids.begin(),ids.end(),id)!=ids.end())return Award::Already;
    ids.push_back(id);
    std::string content=std::string(store_header)+"\n";
    for(auto value:ids)content+=std::to_string(value)+"\n";
    bool written=false;
    {
        FileHandle file{CreateFileW(temporary.c_str(),GENERIC_WRITE,0,nullptr,
                                  CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr)};
        DWORD count=0;
        written=file.handle!=INVALID_HANDLE_VALUE &&
            WriteFile(file.handle,content.data(),static_cast<DWORD>(content.size()),&count,nullptr) &&
            count==content.size() && FlushFileBuffers(file.handle);
    }
    if(!written || !MoveFileExW(temporary.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(temporary.c_str());return Award::Failed;
    }
    return Award::New;
}

}

void achievement_star_credit(unsigned before,unsigned after) {
    if(before!=0 || after!=1)return;
    const auto award=persist_unlock(first_star_id);
    if(award==Award::New) {
        pending_banner=true;banner_age=0;
        std::fprintf(stderr,"[native achievement] unlocked local id=%u\n",first_star_id);
    } else if(award==Award::Failed)
        std::fprintf(stderr,"[native achievement] local store unavailable for id=%u\n",first_star_id);
}

unsigned achievement_banner_phase(uint64_t tick,bool safe_to_display,bool enabled) {
    if(!enabled){pending_banner=false;banner_age=0;return 0;}
    if(!pending_banner || !safe_to_display)return 0;
    if(tick!=last_banner_tick) {
        last_banner_tick=tick;++banner_age;
        if(banner_age==1)std::fprintf(stderr,"[native achievement] banner id=%u tick=%llu\n",
                                     first_star_id,static_cast<unsigned long long>(tick));
        if(banner_age>display_ticks){pending_banner=false;banner_age=0;return 0;}
    }
    return std::min({banner_age,display_ticks+1-banner_age,slide_ticks});
}

void achievement_draw_banner(uint32_t *pixels,unsigned width,unsigned height,unsigned phase) {
    if(!pixels || width<32 || height<32 || phase==0)return;
    const int w=std::min(int(width)-8,std::max(200,int(height*65/100)));
    const int h=std::min(int(height)-4,std::max(44,int(height*10/100)));
    const int margin=std::max(3,int(height/36));
    const int x=(int(width)-w)/2;
    const int y=int(height)-margin-h+int((slide_ticks-std::min(phase,slide_ticks))*(h+margin)/slide_ticks);
    BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=w;info.bmiHeader.biHeight=-h;
    info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    HDC dc=CreateCompatibleDC(nullptr);
    if(!dc)return;
    void *bits=nullptr;HBITMAP bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
    if(!bitmap){DeleteDC(dc);return;}
    auto old_bitmap=SelectObject(dc,bitmap);
    std::memset(bits,0,size_t(w)*h*4);
    const int stroke=std::max(1,h/30), inset=std::max(3,h/9);
    HBRUSH panel=CreateSolidBrush(RGB(30,43,52));HPEN outline=CreatePen(PS_SOLID,stroke,RGB(232,183,89));
    auto old_brush=SelectObject(dc,panel);auto old_pen=SelectObject(dc,outline);
    RoundRect(dc,stroke,stroke,w-stroke,h-stroke,h/3,h/3);
    HBRUSH badge=CreateSolidBrush(RGB(47,128,118));
    SelectObject(dc,badge);Ellipse(dc,inset,inset,h-inset,h-inset);
    HPEN check=CreatePen(PS_SOLID,std::max(2,h/18),RGB(255,245,218));SelectObject(dc,check);
    MoveToEx(dc,h*3/10,h/2,nullptr);LineTo(dc,h*9/20,h*13/20);LineTo(dc,h*7/10,h*7/20);
    SetBkMode(dc,TRANSPARENT);
    HFONT small=CreateFontW(-std::max(9,h/5),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    HFONT large=CreateFontW(-std::max(12,h/3),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    auto old_font=SelectObject(dc,small?small:GetStockObject(DEFAULT_GUI_FONT));
    RECT header{h,inset,w-inset,h/2};SetTextColor(dc,RGB(232,183,89));
    DrawTextW(dc,L"ACHIEVEMENT UNLOCKED",-1,&header,DT_LEFT|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
    SelectObject(dc,large?large:GetStockObject(DEFAULT_GUI_FONT));
    RECT title{h,h/2,w-inset,h-inset};SetTextColor(dc,RGB(255,245,218));
    DrawTextW(dc,L"Twinkling Beginnings",-1,&title,DT_LEFT|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
    GdiFlush();
    const auto *image=static_cast<const uint32_t *>(bits);
    for(int py=0;py<h && y+py<int(height);++py)for(int px=0;px<w;++px) {
        const auto color=image[size_t(py)*w+px]&0x00ffffffu;
        if(color && y+py>=0)pixels[size_t(y+py)*width+x+px]=color|0xff000000u;
    }
    SelectObject(dc,old_font);SelectObject(dc,old_pen);SelectObject(dc,old_brush);SelectObject(dc,old_bitmap);
    if(small)DeleteObject(small);if(large)DeleteObject(large);
    DeleteObject(check);DeleteObject(badge);DeleteObject(outline);DeleteObject(panel);DeleteObject(bitmap);DeleteDC(dc);
}

}

extern "C" void pc_achievement_star_credit(unsigned before,unsigned after) {
    ntr::achievement_star_credit(before,after);
}
