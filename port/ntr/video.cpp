#include "ntr/video.h"

#include "ntr/audio.h"
#include "ntr/gx.h"
#include "ntr/gpu.h"
#include "ntr/input.h"
#include "ntr/mmio.h"
#include "ntr/ppu.h"
#include "ntr/rt.h"
#include "ntr/texture.h"
#include "ntr/minimap_drag.h"
#include "ntr/minimap_hud.h"
#include "ntr/menu_focus.h"
#include "ntr/achievements.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <vector>
#include <chrono>

#if defined(_WIN32)
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace ntr {
namespace {

VideoSettings g_settings;
struct WindowPreferences {unsigned width=1280,height=720;bool maximized=false;};
// Win32 supplies each client dimension as an unsigned 16-bit value in WM_SIZE.
constexpr unsigned long kMaxWindowDimension=std::numeric_limits<uint16_t>::max();
WindowPreferences g_window_preferences;
bool g_open = false;
bool g_menu_open = false;
bool g_menu_was_pressed = false;
Framebuffer g_top;
Framebuffer g_foreground;
Framebuffer g_dialogue_objects;
Framebuffer g_bottom;
Framebuffer g_minimap;
Framebuffer g_editor_map;
Framebuffer g_editor_map_full;
std::array<uint8_t,SCREEN_W*SCREEN_H> g_editor_bg3_hidden,g_editor_bg3_full;
PpuMinimapView g_editor_map_view;
std::vector<uint32_t> g_editor_background;
unsigned g_editor_width=0,g_editor_height=0,g_editor_axis=0;
bool g_editor_active=false,g_editor_dirty=false,g_editor_redraw=false,g_editor_map_ready=false;
bool g_editor_save_failed=false;
bool g_editor_suppress_pointer=false;
uint64_t g_editor_cache_tick=~uint64_t(0);
MinimapDrag g_editor_drag;
MinimapHudBounds g_minimap_bounds;
bool g_minimap_gameplay = false;
struct MinimapCounters {bool active=false;unsigned stars=0,coins=0,lives=0,health=8,character=3;};
struct MinimapTimer {bool active=false;unsigned hundredths=0;};
MinimapCounters g_minimap_counters;
MinimapTimer g_minimap_timer;
bool g_cannon_sight=false;
bool g_cutscene_letter = false;
bool g_dialogue_card_active = false;
bool g_dialogue_card_dark_text = false;
bool g_dialogue_card_choosing = false;
DialogueCardBounds g_dialogue_card_bounds;
bool g_course_clear_active = false;
bool g_pause_screen = false;
bool g_hide_pause_objects = false;
bool g_minigame_active = false;
uint64_t g_minigame_notice_until=0;
bool g_credits_active = false;
bool g_star_select_active = false;
bool g_game_over_active = false;
int g_focus_left=-1,g_focus_top=0,g_focus_right=0,g_focus_bottom=0;
std::vector<uint32_t> g_output;
bool g_gpu = false;
bool g_forced_software = false,g_renderer_failed = false;
VideoRenderer g_active_renderer=VideoRenderer::D3D11;
bool g_active_fsr=false;
unsigned g_output_width=SCREEN_W,g_output_height=SCREEN_H;
uint64_t g_scanout_revision=0;

// The retail dialogue glyphs are a transparent PPU foreground layer. Add a
// contrasting panel only to transparent pixels in that layer, so
// glyphs remain sharp and untouched in both the native GPU and software paths.
uint32_t dialogue_card_color(uint32_t destination, uint32_t source) {
    const unsigned alpha=source>>24;
    const unsigned inverse=255-alpha;
    const unsigned r=(((source>>16)&255)*alpha+((destination>>16)&255)*inverse+127)/255;
    const unsigned g=(((source>>8)&255)*alpha+((destination>>8)&255)*inverse+127)/255;
    const unsigned b=((source&255)*alpha+(destination&255)*inverse+127)/255;
    return 0xff000000u|(r<<16)|(g<<8)|b;
}

// Course-clear headings have a wide fixed text band and no dialogue window.
constexpr DialogueCardBounds kCourseClearCard{0,20,SCREEN_W,154};

void dialogue_card_on_scene(Framebuffer &frame,const DialogueCardBounds &bounds,bool dark_text) {
    const int left=bounds.left,top=bounds.top,right=bounds.right,bottom=bounds.bottom;
    for(int y=top;y<bottom;++y) for(int x=left;x<right;++x) {
        const bool border=x==left || x==right-1 || y==top || y==bottom-1;
        const bool inner_border=x==left+2 || x==right-3 || y==top+2 || y==bottom-3;
        const bool corner=(x<left+4 || x>=right-4) && (y<top+4 || y>=bottom-4);
        if(corner && !border && !inner_border) continue;
        // NPC cards sit above the 3D scene, so keep the character model from
        // washing out the dialogue text through the translucent fill.
        const uint32_t fill=dark_text?0xe8fff0c8u:0xe8172033u;
        const uint32_t color=border?0xe8e8b850u:inner_border?0xffedcf86u:fill;
        auto &pixel=frame.px[y][x];
        pixel=dialogue_card_color(pixel,color);
    }
}

void dialogue_card_on_foreground(Framebuffer &frame,const DialogueCardBounds &bounds,bool dark_text) {
    const int left=bounds.left,top=bounds.top,right=bounds.right,bottom=bounds.bottom;
    for(int y=top;y<bottom;++y) for(int x=left;x<right;++x) {
        const bool border=x==left || x==right-1 || y==top || y==bottom-1;
        const bool inner_border=x==left+2 || x==right-3 || y==top+2 || y==bottom-3;
        const bool corner=(x<left+4 || x>=right-4) && (y<top+4 || y>=bottom-4);
        if(corner && !border && !inner_border) continue;
        auto &pixel=frame.px[y][x];
        if(pixel>>24) continue; // retain every original text and UI pixel
        if(border) pixel=0xe8e8b850u;
        else if(inner_border) pixel=0xffedcf86u;
        else pixel=dark_text?0xe8fff0c8u:0xe8172033u;
    }
}

constexpr std::array<std::array<uint32_t, 2>, 15> kResolutionPresets{{
    {{1280, 720}}, {{1920, 1080}}, {{2560, 1440}}, {{3840, 2160}},
    {{1280, 800}}, {{1920, 1200}}, {{2560, 1600}}, {{3456, 2160}},
    {{1280, 549}}, {{2560, 1097}}, {{3440, 1474}}, {{3840, 1646}},
    {{854, 480}}, {{640, 360}},
    {{256,192}},
}};

const char *aspect_name(uint32_t width, uint32_t height) {
    if (height == 0) return "unknown";
    const double ratio = static_cast<double>(width) / height;
    if(std::abs(ratio-4.0/3.0)<0.035)return "4:3";
    if (std::abs(ratio - 16.0 / 10.0) < 0.035) return "16:10";
    if (std::abs(ratio - 21.0 / 9.0) < 0.035) return "21:9";
    return "16:9";
}

bool mouse_camera_gameplay() {
    return g_settings.camera_mode==1 && g_minimap_gameplay && !g_menu_open &&
        !g_pause_screen && !g_minigame_active && !g_credits_active &&
        !g_course_clear_active && !g_dialogue_card_active && !g_cannon_sight &&
        !g_cutscene_letter;
}

#if defined(_WIN32)
HWND g_window = nullptr;
const char *kWindowClass = "SM64DSNativeVideoWindow";
bool g_mouse_camera_drag = false;
int g_mouse_camera_dx = 0, g_mouse_camera_dy = 0;

bool mouse_camera_context() {
    return mouse_camera_gameplay() && g_window && GetForegroundWindow()==g_window;
}

void clear_mouse_camera_drag() {
    g_mouse_camera_drag=false;
    g_mouse_camera_dx=g_mouse_camera_dy=0;
}

LRESULT CALLBACK video_window_proc(HWND window, UINT message, WPARAM wparam,
                                   LPARAM lparam) {
    if(message==WM_RBUTTONDOWN) g_mouse_camera_drag=mouse_camera_context();
    if(message==WM_RBUTTONUP) g_mouse_camera_drag=false;
    if(message==WM_KILLFOCUS || message==WM_CANCELMODE || message==WM_DESTROY)
        clear_mouse_camera_drag();
    if(message==WM_INPUT && g_mouse_camera_drag) {
        RAWINPUT raw{};
        UINT size=sizeof(raw);
        if(GetRawInputData(reinterpret_cast<HRAWINPUT>(lparam),RID_INPUT,&raw,&size,
                           sizeof(RAWINPUTHEADER))==sizeof(raw) &&
           raw.header.dwType==RIM_TYPEMOUSE && !(raw.data.mouse.usFlags&MOUSE_MOVE_ABSOLUTE)) {
            constexpr int64_t max_counts=2048;
            g_mouse_camera_dx=static_cast<int>(std::clamp(g_mouse_camera_dx+int64_t(raw.data.mouse.lLastX),
                                                          -max_counts,max_counts));
            g_mouse_camera_dy=static_cast<int>(std::clamp(g_mouse_camera_dy+int64_t(raw.data.mouse.lLastY),
                                                          -max_counts,max_counts));
        }
    }
    if(message==WM_SIZE && g_open) {
        if(wparam==SIZE_MAXIMIZED)g_window_preferences.maximized=true;
        else if(wparam==SIZE_RESTORED && LOWORD(lparam) && HIWORD(lparam)) {
            g_window_preferences.width=LOWORD(lparam);g_window_preferences.height=HIWORD(lparam);
            g_window_preferences.maximized=false;
        }
    }
    if(message==WM_EXITSIZEMOVE && g_open)video_save_settings();
    if (message == WM_CLOSE) {
        if(g_open)video_save_settings();
        DestroyWindow(window);
        return 0;
    }
    if (message == WM_DESTROY) {
        g_window = nullptr;
        g_open = false;
        return 0;
    }
    return DefWindowProcA(window, message, wparam, lparam);
}

bool create_window(const char *title) {
    HINSTANCE instance = GetModuleHandleA(nullptr);
    WNDCLASSA wc{};
    wc.lpfnWndProc = video_window_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = kWindowClass;
    RegisterClassA(&wc);

    RECT rect{0, 0, static_cast<LONG>(g_window_preferences.width),
              static_cast<LONG>(g_window_preferences.height)};
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
    g_window = CreateWindowA(kWindowClass, title, WS_OVERLAPPEDWINDOW,
                             CW_USEDEFAULT, CW_USEDEFAULT,
                             rect.right - rect.left, rect.bottom - rect.top,
                             nullptr, nullptr, instance, nullptr);
    if (!g_window) return false;
    // Keep legacy mouse messages for the touch-screen pointer and right-button
    // latch. Raw input supplies relative movement beyond the desktop edges.
    const RAWINPUTDEVICE mouse{0x01,0x02,0,g_window};
    if(!RegisterRawInputDevices(&mouse,1,sizeof(mouse)))
        std::fprintf(stderr,"[video] mouse free look unavailable (Win32 error %lu)\n",GetLastError());
    ShowWindow(g_window, g_window_preferences.maximized?SW_SHOWMAXIMIZED:SW_SHOW);
    UpdateWindow(g_window);
    g_open = true;
    return true;
}

void blend_minimap(uint32_t *dst, uint32_t src, uint8_t opacity) {
    const uint32_t effective_opacity = (((src >> 24) & 255u) * opacity) / 255u;
    if (effective_opacity == 0) return;
    const uint32_t inv = 255u - effective_opacity;
    const uint32_t r = (((src >> 16) & 255u) * effective_opacity + ((*dst >> 16) & 255u) * inv) / 255u;
    const uint32_t g = (((src >> 8) & 255u) * effective_opacity + ((*dst >> 8) & 255u) * inv) / 255u;
    const uint32_t b = ((src & 255u) * effective_opacity + (*dst & 255u) * inv) / 255u;
    *dst = 0xFF000000u | (r << 16) | (g << 8) | b;
}

void draw_menu_text(HDC dc, int x, int y, const char *text, COLORREF color) {
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    TextOutA(dc, x, y, text, static_cast<int>(lstrlenA(text)));
}

void draw_settings_menu(HDC dc) {
    if (!g_menu_open) return;
    RECT area{};
    GetClientRect(g_window, &area);
    RECT panel{12, 12, std::max(272L, std::min(532L, area.right - 12)), 400};
    HBRUSH brush = CreateSolidBrush(RGB(16, 22, 34));
    FillRect(dc, &panel, brush);
    DeleteObject(brush);
    HFONT font = CreateFontA(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                            CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                            DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    HGDIOBJ old_font = SelectObject(dc, font);
    VideoSettings s = video_get_settings();
    char line[160];
    draw_menu_text(dc, 28, 23, "Native PC settings  (F1 closes)", RGB(255, 220, 92));
    wsprintfA(line, "Resolution: %lu x %lu (%s)   [R cycles presets]",
              s.width, s.height, aspect_name(s.width, s.height));
    draw_menu_text(dc, 28, 51, line, RGB(245, 248, 255));
    wsprintfA(line, "Frame pacing: %lu FPS   [F changes 60 / 120 / 240]", rt_target_fps());
    draw_menu_text(dc, 28, 78, line, RGB(245, 248, 255));
    wsprintfA(line, "Minimap: %s   [M toggles]", s.minimap ? "on" : "off");
    draw_menu_text(dc, 28, 105, line, RGB(245, 248, 255));
    wsprintfA(line, "Map opacity: %u%%   [- / + adjusts]", (unsigned)(s.minimap_opacity * 100u / 255u));
    draw_menu_text(dc, 28, 132, line, RGB(245, 248, 255));
    wsprintfA(line, "Map size: %u%%   [ [ / ] adjusts]", s.minimap_scale / 10);
    draw_menu_text(dc, 28, 159, line, RGB(245, 248, 255));
    wsprintfA(line, "Map position: %u%%, %u%%   [arrow keys move]",
              s.minimap_x / 10, s.minimap_y / 10);
    draw_menu_text(dc, 28, 187, line, RGB(245, 248, 255));
    wsprintfA(line, "2D/HUD scaling: %s   [H toggles crisp pixels]",
              s.upscale_2d ? "pixel-crisp" : "smooth");
    draw_menu_text(dc, 28, 215, line, RGB(245, 248, 255));
    wsprintfA(line, "Texture quality: %s%s   [T cycles]",
              texture_quality_name(s.texture_quality),
              texture_pack_status(s.texture_quality));
    draw_menu_text(dc, 28, 245, line, RGB(245, 248, 255));
    wsprintfA(line, "Map orientation: %s   [O toggles]",
              s.minimap_rotate_with_player ? "Rotate with camera" : "Upright");
    draw_menu_text(dc, 28, 274, line, RGB(245, 248, 255));
    wsprintfA(line, "Touch target: %s   [V toggles]",
              s.minimap_hide_touch_target ? "hidden" : "shown");
    draw_menu_text(dc, 28, 302, line, RGB(245, 248, 255));
    wsprintfA(line,"Minigame screens: %s   [L cycles layout]",screen_layout_name(s.minigame_layout));
    draw_menu_text(dc,28,332,line,RGB(245,248,255));
    draw_menu_text(dc, 28, 362, "Mouse: touch input   |   Xbox: left stick moves", RGB(180, 196, 220));
    SelectObject(dc, old_font);
    DeleteObject(font);
}

const char *capture_name(const char *base, uint64_t tick, char (&buffer)[1024], unsigned slot=0) {
    if (!base || !base[0] || !tick) return base;
    size_t length = std::strlen(base);
    if (length>=4 && std::strcmp(base+length-4,".bmp")==0) length-=4;
    const int written=slot?
        std::snprintf(buffer,sizeof(buffer),"%.*s-%llu-p%u.bmp",int(length),base,
                      static_cast<unsigned long long>(tick),slot):
        std::snprintf(buffer,sizeof(buffer),"%.*s-%llu.bmp",int(length),base,
                      static_cast<unsigned long long>(tick));
    return written>0 && static_cast<size_t>(written)<sizeof(buffer) ? buffer : nullptr;
}
void capture_framebuffer_if_requested() {
    static bool captured = false;
    static uint64_t presentation_count = 0;
    static uint64_t last_scheduled_tick = 0;
    static unsigned last_scheduled_slot = 0;
    static const bool capture_subframes=std::getenv("SM64DS_PC_FRAME_CAPTURE_SUBFRAMES")!=nullptr;
    const char *schedule = std::getenv("SM64DS_PC_FRAME_CAPTURE_TICKS");
    uint64_t shot_tick=0;
    const unsigned slot=capture_subframes && schedule?unsigned(rt_presentation_phase()*4):0;
    if (schedule && schedule[0]) {
        while (*schedule) {
            char *end=nullptr;
            const auto candidate=std::strtoull(schedule,&end,10);
            const bool next_subframe=slot>last_scheduled_slot && candidate==last_scheduled_tick &&
                candidate==rt_frame();
            if (end!=schedule && (!*end || *end==',') &&
                (candidate>last_scheduled_tick || next_subframe) &&
                candidate<=rt_frame() && (!shot_tick || candidate<shot_tick)) shot_tick=candidate;
            const char *next=std::strchr(schedule,',');
            if (!next) break;
            schedule=next+1;
        }
        if (!shot_tick) return;
    }
    const char *latest = std::getenv("SM64DS_PC_FRAME_CAPTURE_LATEST");
    const bool keep_latest = latest && latest[0] && latest[0] != '0';
    if (captured && !keep_latest && !shot_tick) return;
    char filename[1024];
    const char *path = capture_name(std::getenv("SM64DS_PC_FRAME_CAPTURE"),shot_tick,filename,slot);
    if (!path || !path[0]) return;
    ++presentation_count;
    const char *after_value = std::getenv("SM64DS_PC_FRAME_CAPTURE_AFTER");
    const unsigned long long after = after_value && after_value[0]
        ? std::strtoull(after_value, nullptr, 10) : 1;
    if (!shot_tick && presentation_count < after) return;
    const char *tick_value = std::getenv("SM64DS_PC_FRAME_CAPTURE_AFTER_TICK");
    if (!shot_tick && tick_value && rt_frame() < std::strtoull(tick_value, nullptr, 10)) return;

    // Read back the actual native render target only for requested captures.
    // Ordinary GPU presentation never copies the 4K frame through the CPU.
    if (g_gpu && !g_editor_active && !gpu_readback(g_output,g_output_width,g_output_height)) return;
    FILE *file = std::fopen(path, "wb");
    if (!file) return;
    const uint32_t pixel_bytes = static_cast<uint32_t>(g_output.size() * sizeof(uint32_t));
    BITMAPFILEHEADER file_header{};
    BITMAPINFOHEADER info_header{};
    file_header.bfType = 0x4d42;
    file_header.bfOffBits = sizeof(file_header) + sizeof(info_header);
    file_header.bfSize = file_header.bfOffBits + pixel_bytes;
    info_header.biSize = sizeof(info_header);
    info_header.biWidth = g_output_width;
    info_header.biHeight = -static_cast<LONG>(g_output_height);
    info_header.biPlanes = 1;
    info_header.biBitCount = 32;
    info_header.biCompression = BI_RGB;
    info_header.biSizeImage = pixel_bytes;
    const bool ok = std::fwrite(&file_header, sizeof(file_header), 1, file) == 1 &&
                    std::fwrite(&info_header, sizeof(info_header), 1, file) == 1 &&
                    std::fwrite(g_output.data(), sizeof(uint32_t), g_output.size(), file) ==
                        g_output.size();
    std::fclose(file);
    if (ok) {
        std::fprintf(stderr,"[native capture] tick=%llu raster=%ux%u triangles=%u adapter=%s\n",
            static_cast<unsigned long long>(rt_frame()),g_output_width,g_output_height,
            g_gpu?gpu_triangle_count():0,g_gpu?gpu_adapter():"software 256x192");
        captured = true;
        if (shot_tick) {
            last_scheduled_tick=shot_tick;
            last_scheduled_slot=slot;
        }
        char additional[1024];
        if (const char *sub = std::getenv("SM64DS_PC_SUB_CAPTURE")) {
            if (const char *name=capture_name(sub,shot_tick,additional,slot)) {
                ppu_write_bmp(name, g_bottom);
                char state_path[1100];
                if (std::snprintf(state_path,sizeof(state_path),"%s.state",name)>0) {
                    if (FILE *state=std::fopen(state_path,"wb")) {
                        const uint32_t control=static_cast<uint32_t>(io_read(0x04001000,4));
                        std::fwrite(&control,1,4,state);
                        std::fwrite(reinterpret_cast<const void *>(0x07000400),1,0x400,state);
                        std::fwrite(reinterpret_cast<const void *>(0x06600000),1,0x20000,state);
                        std::fwrite(reinterpret_cast<const void *>(0x05000600),1,0x200,state);
                        std::fclose(state);
                    }
                }
            }
        }
        // Diagnostic layers before the GPU composites the 3D scene.
        if (const char *base = std::getenv("SM64DS_PC_BASE_CAPTURE"))
            if (const char *name=capture_name(base,shot_tick,additional,slot)) ppu_write_bmp(name, g_top);
        if (const char *foreground = std::getenv("SM64DS_PC_FOREGROUND_CAPTURE"))
            if (const char *name=capture_name(foreground,shot_tick,additional,slot)) ppu_write_bmp(name, g_foreground);
        // Inspect the displayed 3D geometry independently of the 2D layers.
        // This is opt-in and runs only when a scheduled screenshot is taken.
        if (const char *geometry = std::getenv("SM64DS_PC_GEOMETRY_CAPTURE")) {
            if (const char *name=capture_name(geometry,shot_tick,additional,slot)) {
                Framebuffer layer{};
                for(auto &row:layer.px) for(auto &pixel:row) pixel=0xff000000u;
                gx_render(layer);
                ppu_write_bmp(name,layer);
            }
        }
        if (const char *geometry = std::getenv("SM64DS_PC_PENDING_GEOMETRY_CAPTURE")) {
            if (const char *name=capture_name(geometry,shot_tick,additional,slot)) {
                Framebuffer layer{};
                for(auto &row:layer.px) for(auto &pixel:row) pixel=0xff000000u;
                gx_render_pending(layer);
                ppu_write_bmp(name,layer);
            }
        }
        if (const char *map = std::getenv("SM64DS_PC_MAP_CAPTURE"))
            if (const char *name=capture_name(map,shot_tick,additional,slot))
                ppu_write_bmp(name, g_settings.minimap && !g_pause_screen && g_minimap_gameplay &&
                    g_settings.minimap_hide_touch_target ? g_minimap : g_bottom);
    }
}
void draw_minigame_unavailable(Framebuffer &frame) {
    static constexpr int width=208,height=26,left=(SCREEN_W-width)/2,top=157;
    // Rasterize once at the screen's native size so all backends share the notice.
    static const auto pixels=[] {
        std::vector<uint32_t> result;
        HDC dc=CreateCompatibleDC(nullptr);
        if(!dc)return result;
        BITMAPINFO info{};
        info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth=width;
        info.bmiHeader.biHeight=-height;
        info.bmiHeader.biPlanes=1;
        info.bmiHeader.biBitCount=32;
        info.bmiHeader.biCompression=BI_RGB;
        void *bits=nullptr;
        HBITMAP bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
        if(bitmap && bits) {
            const auto previous=SelectObject(dc,bitmap);
            auto *data=static_cast<uint32_t *>(bits);
            std::fill(data,data+width*height,0xff211b14u);
            HFONT font=CreateFontA(-13,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,
                ANSI_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,"Segoe UI");
            const auto old_font=font?SelectObject(dc,font):nullptr;
            SetBkMode(dc,TRANSPARENT);
            SetTextColor(dc,RGB(255,244,205));
            RECT box{0,0,width,height};
            DrawTextA(dc,"Minigame unavailable",-1,&box,
                DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
            GdiFlush();
            result.assign(data,data+width*height);
            for(auto &pixel:result)pixel|=0xff000000u;
            std::fill(result.begin(),result.begin()+width,0xffd09638u);
            std::fill(result.end()-width,result.end(),0xffd09638u);
            if(old_font)SelectObject(dc,old_font);
            if(font)DeleteObject(font);
            SelectObject(dc,previous);
        }
        if(bitmap)DeleteObject(bitmap);
        DeleteDC(dc);
        return result;
    }();
    if(!pixels.empty())
        for(int y=0;y<height;++y)
            std::copy_n(pixels.data()+y*width,width,&frame.px[top+y][left]);
}

// Editor uses a clean frozen render target. GDI captions are rendered into
// the same CPU pixels as the map so saved screenshots match the actual page.
void render_minimap_editor() {
    g_output=g_editor_background;
    g_output_width=g_editor_width;g_output_height=g_editor_height;
    const int w=int(g_output_width),h=int(g_output_height);
    BITMAPINFO bmi{};bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth=w;bmi.bmiHeader.biHeight=-h;
    bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;bmi.bmiHeader.biCompression=BI_RGB;
    void *bits=nullptr;HDC dc=CreateCompatibleDC(nullptr);
    HBITMAP bitmap=CreateDIBSection(dc,&bmi,DIB_RGB_COLORS,&bits,nullptr,0);
    if(dc && bitmap && bits) {
        const auto previous=SelectObject(dc,bitmap);
        std::memcpy(bits,g_output.data(),g_output.size()*4);
        const int font_size=std::max(8,h/43),margin=std::max(4,w/80);
        RECT footer{0,std::max(0,h-font_size*5),w,h};
        FillRect(dc,&footer,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        HFONT font=CreateFontA(-font_size,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,
            ANSI_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,"Segoe UI");
        const auto old_font=SelectObject(dc,font);SetBkMode(dc,TRANSPARENT);
        SetTextColor(dc,RGB(255,225,95));
        const char *title="MINIMAP POSITION - drag the map";
        TextOutA(dc,margin,footer.top+font_size/3,title,int(std::strlen(title)));
        char value[160];
        std::snprintf(value,sizeof(value),"%sX %.1f%%    %sY %.1f%%    %s",
            g_editor_axis==0?"> ":"",g_settings.minimap_x/10.0,
            g_editor_axis==1?"> ":"",g_settings.minimap_y/10.0,
            g_editor_save_failed?"SAVE FAILED":g_editor_drag.active?"Release to save":"Saved");
        SetTextColor(dc,g_editor_save_failed?RGB(255,100,100):RGB(255,255,255));
        TextOutA(dc,margin,footer.top+font_size*2,value,int(std::strlen(value)));
        const char *help="D-pad: select/adjust   L/R: pages   B: back";
        TextOutA(dc,margin,footer.top+font_size*7/2,help,int(std::strlen(help)));
        GdiFlush();std::memcpy(g_output.data(),bits,g_output.size()*4);
        SelectObject(dc,old_font);SelectObject(dc,previous);DeleteObject(font);
    }
    if(bitmap)DeleteObject(bitmap);if(dc)DeleteDC(dc);
    const auto &map=g_settings.minimap_hide_touch_target?g_editor_map:g_editor_map_full;
    std::array<uint8_t,SCREEN_W*SCREEN_H> transparent{};
    video_minimap_transparency_mask(&map.px[0][0],transparent.data(),SCREEN_W,SCREEN_H);
    const auto bounds=minimap_visible_bounds(transparent.data(),SCREEN_W,SCREEN_H);
    const auto placement=minimap_visible_placement(g_settings,bounds);
    const int left=w*placement.minimap_x/1000,top=h*placement.minimap_y/1000;
    const int mw=std::max(1,w*g_settings.minimap_scale/1000),mh=std::max(1,h*g_settings.minimap_scale/1000);
    static std::vector<uint32_t> packed;
    const bool use_pack=ppu_minimap_pack_ready(g_editor_map_view,g_settings.texture_quality==TextureQuality::Upscaled);
    if(use_pack) {
        const auto &visible_bg3=g_settings.minimap_hide_touch_target?g_editor_bg3_hidden:g_editor_bg3_full;
        ppu_minimap_pack_draw(g_editor_map_view,&map.px[0][0],visible_bg3.data(),mw,mh,packed);
    }
    for(int y=0;y<mh && top+y<h;++y)for(int x=0;x<mw && left+x<w;++x) {
        const int sy=y*SCREEN_H/mh,sx=x*SCREEN_W/mw;
        if(!transparent[sy*SCREEN_W+sx]) {
            const auto color=use_pack?packed[size_t(y)*mw+x]:map.px[sy][sx];
            blend_minimap(&g_output[size_t(top+y)*w+left+x],color,g_settings.minimap_opacity);
        }
    }
    const uint32_t border=g_editor_drag.active?0xff80ffff:0xffffdc40;
    const int edge_left=std::min(w-1,left+mw*int(bounds.left)/1000);
    const int edge_top=std::min(h-1,top+mh*int(bounds.top)/1000);
    const int right=std::min(w-1,left+(mw*int(bounds.right)+999)/1000-1);
    const int bottom=std::min(h-1,top+(mh*int(bounds.bottom)+999)/1000-1);
    for(int x=edge_left;x<=right;++x) {g_output[size_t(edge_top)*w+x]=border;g_output[size_t(bottom)*w+x]=border;}
    for(int y=edge_top;y<=bottom;++y) {g_output[size_t(y)*w+edge_left]=border;g_output[size_t(y)*w+right]=border;}
    g_editor_redraw=false;
}

void update_minimap_drag(bool down,int x,int y) {
    const bool was_active=g_editor_drag.active;
    const auto &map=g_settings.minimap_hide_touch_target?g_editor_map:g_editor_map_full;
    std::array<uint8_t,SCREEN_W*SCREEN_H> transparent{};
    video_minimap_transparency_mask(&map.px[0][0],transparent.data(),SCREEN_W,SCREEN_H);
    const auto bounds=minimap_visible_bounds(transparent.data(),SCREEN_W,SCREEN_H);
    if(g_editor_drag.update(down,x,y,g_settings.minimap_scale,g_settings.minimap_x,g_settings.minimap_y,bounds)) {
        g_editor_dirty=true;g_editor_redraw=true;
    }
    if(was_active!=g_editor_drag.active)g_editor_redraw=true;
    if(was_active && !down && g_editor_dirty) {
        g_editor_save_failed=!video_save_settings();
        if(!g_editor_save_failed)g_editor_dirty=false;
        std::fprintf(stderr,"[minimap editor] release tick=%llu pos=%u,%u saved=%d\n",
            static_cast<unsigned long long>(rt_frame()),g_settings.minimap_x,g_settings.minimap_y,int(!g_editor_save_failed));
    }
}
#endif

void clamp_settings(VideoSettings &s) {
    if(static_cast<unsigned>(s.renderer)>1)s.renderer=VideoRenderer::D3D11;
    if(static_cast<unsigned>(s.minigame_layout)>=minigame_layout_count) s.minigame_layout=MinigameLayout::TopBottom;
    if(s.camera_zoom>3) s.camera_zoom=0;
    s.camera_sensitivity=std::clamp<uint16_t>(s.camera_sensitivity,25,300);
    if(s.camera_acceleration>2)s.camera_acceleration=1;
    if(static_cast<unsigned>(s.audio_layout)>2)s.audio_layout=AudioLayout::Stereo;
    const InputBindings defaults;
    for(unsigned i=0;i<binding_count;++i) {
        if(s.bindings.keys[i] && !valid_key_binding(s.bindings.keys[i]))s.bindings.keys[i]=defaults.keys[i];
        if(s.bindings.pad[i] && !valid_pad_binding(s.bindings.pad[i]))s.bindings.pad[i]=defaults.pad[i];
        if(i>=camera_turn_left_binding) {
            // Existing settings could already assign the new default inputs.
            // Give the saved older binding priority over the new default.
            const auto key=s.bindings.keys.begin()+i;
            const auto pad=s.bindings.pad.begin()+i;
            if(std::find(s.bindings.keys.begin(),key,*key)!=key)*key=0;
            if(std::find(s.bindings.pad.begin(),pad,*pad)!=pad)*pad=0;
        }
    }
    s.left_stick_deadzone=std::min<uint8_t>(s.left_stick_deadzone,50);
    s.right_stick_deadzone=std::min<uint8_t>(s.right_stick_deadzone,50);
    if(static_cast<unsigned>(s.render_distance)>3) s.render_distance=RenderDistance::Minimum;
    if(s.texture_quality>TextureQuality::Generated4K) s.texture_quality=TextureQuality::Original;
    if(s.anisotropic_filtering!=2 && s.anisotropic_filtering!=4 &&
       s.anisotropic_filtering!=8 && s.anisotropic_filtering!=16) s.anisotropic_filtering=0;
    if(s.fsr>FsrMode::Performance)s.fsr=FsrMode::Off;
    s.width = std::max(256u, std::min(s.width, 3840u));
    s.height = std::max(192u, std::min(s.height, 2160u));
    s.minimap_scale = std::max<uint16_t>(100, std::min<uint16_t>(s.minimap_scale, 500));
    // Source-texture padding may be outside the screen. Placement is limited
    // using the actual map pixels once a gameplay map is available.
    s.minimap_x = std::min<uint16_t>(s.minimap_x, 1000);
    s.minimap_y = std::min<uint16_t>(s.minimap_y, 1000);
}

#if defined(_WIN32)
bool fsr_requested() {
    return g_settings.renderer==VideoRenderer::D3D11 && g_settings.fsr!=FsrMode::Off;
}

void open_requested_renderer() {
    g_renderer_failed=false;
    g_active_fsr=fsr_requested();
    g_gpu=!g_forced_software && gpu_open(g_window,false,g_settings.renderer,g_active_fsr);
    if(!g_forced_software && !g_gpu && g_settings.renderer==VideoRenderer::OpenGLSoftware) {
        g_renderer_failed=true;
        g_settings.renderer=VideoRenderer::D3D11;
        g_active_fsr=fsr_requested();
        g_gpu=gpu_open(g_window,false,g_settings.renderer,g_active_fsr);
        video_save_settings();
        std::fprintf(stderr,"[video] OpenGL CPU unavailable; restored D3D11\n");
    }
    g_active_renderer=g_settings.renderer;
    gpu_set_anisotropic_filtering(g_settings.anisotropic_filtering);
    texture_set_backend(g_gpu?TextureBackend::NativeGpu:TextureBackend::SoftwareReference);
}
#endif

}  // namespace

bool video_open(const char *title) {
#if defined(_WIN32)
    if (g_window) return true;
    video_load_settings();
    if (!create_window(title ? title : "Super Mario 64 DS")) return false;
    const char *software=std::getenv("SM64DS_PC_SOFTWARE_VIDEO");
    g_forced_software=software && software[0]=='1';
    open_requested_renderer();
    if (!g_gpu) std::fprintf(stderr,"[video] using original 256x192 software renderer; native 4K unavailable in this mode\n");
    return true;
#else
    (void)title;
    return false;
#endif
}

void video_close() {
    g_cannon_sight=false;
    video_set_minimap_editor(false);
    g_editor_background.clear();g_editor_map_ready=false;g_editor_cache_tick=~uint64_t(0);
    gpu_close(); g_gpu=false;
    texture_set_backend(TextureBackend::CpuDecode);
#if defined(_WIN32)
    if (g_window) DestroyWindow(g_window);
#endif
    g_open = false;
    g_minigame_active = false;
    g_minigame_notice_until=0;
    g_credits_active = false;
    g_star_select_active = false;
    g_game_over_active = false;
    video_set_cutscene_letter(false);
    g_output.clear();
    ++g_scanout_revision;
}

bool video_is_open() { return g_open; }
VideoSettings video_get_settings() { return g_settings; }

void video_take_camera_mouse_motion(bool camera_allowed,int &dx,int &dy) {
    dx=dy=0;
    const bool gameplay=camera_allowed && mouse_camera_gameplay();
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if(automation && std::strcmp(automation,"1")==0) {
        // Isolated replay supplies relative counts at the window input boundary,
        // without moving the desktop pointer or bypassing scene/mode checks.
        static uint64_t last_sample=~uint64_t(0);
        const auto tick=rt_frame();
        if(!gameplay || tick==last_sample) return;
        last_sample=tick;
        const char *segment=std::getenv("SM64DS_PC_TEST_MOUSE_LOOK");
        while(segment && *segment) {
            unsigned long long begin=0,end=0;
            int x=0,y=0,count=0;
            if(std::sscanf(segment,"%llu:%llu:%d:%d%n",&begin,&end,&x,&y,&count)==4 &&
                (!segment[count] || segment[count]==',') && tick>=begin && tick<end) {
                dx=std::clamp(x,-2048,2048);
                dy=std::clamp(y,-2048,2048);
                return;
            }
            const char *next=std::strchr(segment,',');
            segment=next?next+1:nullptr;
        }
        return;
    }
#if defined(_WIN32)
    if(!gameplay || !g_window || GetForegroundWindow()!=g_window) {
        clear_mouse_camera_drag();
        return;
    }
    // A release outside the client may skip WM_RBUTTONUP. End the drag
    // while preserving movement already received before that release.
    const int physical_button=GetSystemMetrics(SM_SWAPBUTTON)?VK_LBUTTON:VK_RBUTTON;
    if(!(GetAsyncKeyState(physical_button)&0x8000)) g_mouse_camera_drag=false;
    dx=g_mouse_camera_dx;
    dy=g_mouse_camera_dy;
    g_mouse_camera_dx=g_mouse_camera_dy=0;
#endif
}
const char *video_renderer_notice() {
    if(g_renderer_failed)return "OPENGL CPU UNAVAILABLE";
    if(g_settings.fsr==FsrMode::Off)return "";
    if(!g_gpu || g_settings.renderer!=VideoRenderer::D3D11)return "FSR NEEDS D3D11 GPU";
    if(fsr_upscales(g_settings.fsr) && g_settings.motion_blur)return "FSR NEEDS BLUR OFF";
    return gpu_fsr_notice();
}

bool video_load_settings(const char *path) {
    const char *filename = path && path[0] ? path : std::getenv("SM64DS_PC_SETTINGS_FILE");
    if(!filename || !*filename)filename="sm64ds_pc.ini";
    FILE *file = std::fopen(filename, "rb");
    if (!file) return false;

    VideoSettings loaded;
    WindowPreferences loaded_window;
    bool has_quality=false,legacy_upscaled=false;
    char line[160];
    while (std::fgets(line, sizeof(line), file)) {
        char *equals = std::strchr(line, '=');
        if (!equals) continue;
        *equals++ = '\0';
        char *end = nullptr;
        const unsigned long value = std::strtoul(equals, &end, 10);
        if (end == equals) continue;
        unsigned binding_index=0;int consumed=0;
        if(std::sscanf(line,"key_bind_%u%n",&binding_index,&consumed)==1 && line[consumed]==0 && binding_index<binding_count) {
            if(value==0 || valid_key_binding(value))loaded.bindings.keys[binding_index]=static_cast<uint16_t>(value);
            continue;
        }
        consumed=0;
        if(std::sscanf(line,"pad_bind_%u%n",&binding_index,&consumed)==1 && line[consumed]==0 && binding_index<binding_count) {
            if(value==0 || (value<=0x3ffff && valid_pad_binding(value)))loaded.bindings.pad[binding_index]=static_cast<uint32_t>(value);
            continue;
        }
        if (std::strcmp(line, "width") == 0) loaded.width = static_cast<uint32_t>(value);
        else if (std::strcmp(line, "height") == 0) loaded.height = static_cast<uint32_t>(value);
        else if(std::strcmp(line,"window_width")==0)loaded_window.width=static_cast<unsigned>(std::min(value,kMaxWindowDimension));
        else if(std::strcmp(line,"window_height")==0)loaded_window.height=static_cast<unsigned>(std::min(value,kMaxWindowDimension));
        else if(std::strcmp(line,"window_maximized")==0)loaded_window.maximized=value==1;
        else if (std::strcmp(line, "target_fps") == 0) loaded.target_fps = static_cast<uint32_t>(value);
        else if (std::strcmp(line, "camera_zoom") == 0) loaded.camera_zoom = value<=3 ? static_cast<uint8_t>(value) : 0;
        else if (std::strcmp(line, "camera_mode") == 0) loaded.camera_mode = value<=1 ? static_cast<uint8_t>(value) : 0;
        else if (std::strcmp(line,"camera_sensitivity")==0) loaded.camera_sensitivity=static_cast<uint16_t>(std::clamp(value,25ul,300ul));
        else if (std::strcmp(line,"camera_invert_x")==0) loaded.camera_invert_x=value==1;
        else if (std::strcmp(line,"camera_invert_y")==0) loaded.camera_invert_y=value==1;
        else if (std::strcmp(line,"camera_acceleration")==0) loaded.camera_acceleration=value<=2?static_cast<uint8_t>(value):1;
        else if (std::strcmp(line,"left_stick_deadzone")==0) loaded.left_stick_deadzone=static_cast<uint8_t>(std::min(value,50ul));
        else if (std::strcmp(line,"right_stick_deadzone")==0) loaded.right_stick_deadzone=static_cast<uint8_t>(std::min(value,50ul));
        else if (std::strcmp(line, "classic_physics") == 0) loaded.classic_physics = value == 1;
        else if (std::strcmp(line, "always_run") == 0) loaded.always_run = value == 1;
        else if (std::strcmp(line, "render_distance") == 0) loaded.render_distance = value<=3 ? static_cast<RenderDistance>(value) : RenderDistance::Minimum;
        else if (std::strcmp(line, "stay_in_stage_after_star") == 0) loaded.stay_in_stage_after_star = value == 1;
        else if (std::strcmp(line, "brain_rot_text") == 0) loaded.brain_rot_text = value == 1;
        else if (std::strcmp(line,"pause_music_rec_room")==0) loaded.pause_music_rec_room=value==1;
        else if (std::strcmp(line,"achievement_notifications")==0) loaded.achievement_notifications=value==1;
        else if (std::strcmp(line,"toad_casino")==0) loaded.toad_casino=value==1;
        else if (std::strcmp(line,"luigi_casino")==0) loaded.luigi_casino=value==1;
        else if (std::strcmp(line,"audio_layout")==0) loaded.audio_layout=value<=2?static_cast<AudioLayout>(value):AudioLayout::Stereo;
        else if (std::strcmp(line,"music_remastered")==0) loaded.remastered_music=value==1;
        else if (std::strcmp(line,"motion_blur")==0) loaded.motion_blur=value==1;
        else if (std::strcmp(line, "anisotropic_filtering") == 0) loaded.anisotropic_filtering=static_cast<uint8_t>(std::min(value,255ul));
        else if (std::strcmp(line, "fsr") == 0 && value<=static_cast<unsigned>(FsrMode::Performance)) loaded.fsr=static_cast<FsrMode>(value);
        else if (std::strcmp(line, "renderer") == 0) loaded.renderer=value==1?VideoRenderer::OpenGLSoftware:VideoRenderer::D3D11;
        else if (std::strcmp(line, "minigame_layout") == 0) loaded.minigame_layout=value<minigame_layout_count?static_cast<MinigameLayout>(value):MinigameLayout::TopBottom;
        else if (std::strcmp(line, "minimap") == 0) loaded.minimap = value != 0;
        else if (std::strcmp(line, "minimap_opacity") == 0) loaded.minimap_opacity = static_cast<uint8_t>(std::min(value, 255ul));
        else if (std::strcmp(line, "minimap_scale") == 0) loaded.minimap_scale = static_cast<uint16_t>(std::min(value, 65535ul));
        else if (std::strcmp(line, "minimap_x") == 0) loaded.minimap_x = static_cast<uint16_t>(std::min(value, 65535ul));
        else if (std::strcmp(line, "minimap_y") == 0) loaded.minimap_y = static_cast<uint16_t>(std::min(value, 65535ul));
        else if (std::strcmp(line, "minimap_rotate_with_player") == 0 || std::strcmp(line, "minimap_rotate_with_camera") == 0) loaded.minimap_rotate_with_player = value != 0;
        else if (std::strcmp(line, "minimap_hide_touch_target") == 0) loaded.minimap_hide_touch_target = value != 0;
        else if (std::strcmp(line, "upscale_2d") == 0) loaded.upscale_2d = value != 0;
        else if (std::strcmp(line, "hd_textures") == 0) legacy_upscaled = value != 0;
        else if (std::strcmp(line, "texture_quality") == 0) {
            has_quality=true;
            loaded.texture_quality=value<=static_cast<unsigned>(TextureQuality::Generated4K)
                ?static_cast<TextureQuality>(value):TextureQuality::Original;
        }
    }
    const bool read_ok = !std::ferror(file);
    std::fclose(file);
    if (!read_ok) return false;

    if(!has_quality && legacy_upscaled) loaded.texture_quality=TextureQuality::Upscaled;
    clamp_settings(loaded);
    if (loaded.target_fps != 60 && loaded.target_fps != 120 && loaded.target_fps != 240)
        loaded.target_fps = 60;
    g_settings = loaded;
    ++g_scanout_revision;
    audio_set_layout(g_settings.audio_layout);
    audio_set_remastered_music(g_settings.remastered_music);
    loaded_window.width=std::max(320u,loaded_window.width);
    loaded_window.height=std::max(240u,loaded_window.height);
    g_window_preferences=loaded_window;
    rt_set_target_fps(g_settings.target_fps);
    texture_set_quality(g_settings.texture_quality);
    gpu_set_anisotropic_filtering(g_settings.anisotropic_filtering);
    return true;
}

bool video_save_settings(const char *path) {
    const char *filename = path && path[0] ? path : std::getenv("SM64DS_PC_SETTINGS_FILE");
    if(!filename || !*filename)filename="sm64ds_pc.ini";
    char temporary[1024];
    const int length = std::snprintf(temporary, sizeof(temporary), "%s.tmp", filename);
    if (length < 0 || static_cast<size_t>(length) >= sizeof(temporary)) return false;
    FILE *file = std::fopen(temporary, "wb");
    if (!file) return false;
    bool write_ok = std::fprintf(file,
        "window_width=%u\nwindow_height=%u\nwindow_maximized=%u\nwidth=%u\nheight=%u\ntarget_fps=%u\nminimap=%u\nminimap_opacity=%u\n"
        "minimap_scale=%u\nminimap_x=%u\nminimap_y=%u\nupscale_2d=%u\nhd_textures=%u\n"
        "minimap_rotate_with_player=%u\nminimap_hide_touch_target=%u\ntexture_quality=%u\nanisotropic_filtering=%u\nminigame_layout=%u\nrenderer=%u\nstay_in_stage_after_star=%u\nbrain_rot_text=%u\ncamera_zoom=%u\ncamera_mode=%u\nalways_run=%u\nclassic_physics=%u\nrender_distance=%u\n"
        "camera_sensitivity=%u\ncamera_invert_x=%u\ncamera_invert_y=%u\ncamera_acceleration=%u\nleft_stick_deadzone=%u\nright_stick_deadzone=%u\npause_music_rec_room=%u\naudio_layout=%u\nmusic_remastered=%u\nmotion_blur=%u\nfsr=%u\nachievement_notifications=%u\ntoad_casino=%u\nluigi_casino=%u\n",
        g_window_preferences.width,g_window_preferences.height,g_window_preferences.maximized?1u:0u,
        g_settings.width, g_settings.height, rt_target_fps(), g_settings.minimap ? 1u : 0u,
        static_cast<unsigned>(g_settings.minimap_opacity),
        static_cast<unsigned>(g_settings.minimap_scale),
        static_cast<unsigned>(g_settings.minimap_x), static_cast<unsigned>(g_settings.minimap_y),
        g_settings.upscale_2d ? 1u : 0u, g_settings.texture_quality==TextureQuality::Upscaled ? 1u : 0u,
        g_settings.minimap_rotate_with_player ? 1u : 0u,
        g_settings.minimap_hide_touch_target ? 1u : 0u,
        static_cast<unsigned>(g_settings.texture_quality),
        static_cast<unsigned>(g_settings.anisotropic_filtering),static_cast<unsigned>(g_settings.minigame_layout),
        static_cast<unsigned>(g_settings.renderer),g_settings.stay_in_stage_after_star ? 1u : 0u,g_settings.brain_rot_text ? 1u : 0u,static_cast<unsigned>(g_settings.camera_zoom),static_cast<unsigned>(g_settings.camera_mode),g_settings.always_run ? 1u : 0u,unsigned(g_settings.classic_physics),static_cast<unsigned>(g_settings.render_distance),
        unsigned(g_settings.camera_sensitivity),unsigned(g_settings.camera_invert_x),unsigned(g_settings.camera_invert_y),unsigned(g_settings.camera_acceleration),unsigned(g_settings.left_stick_deadzone),unsigned(g_settings.right_stick_deadzone),unsigned(g_settings.pause_music_rec_room),unsigned(g_settings.audio_layout),unsigned(g_settings.remastered_music),unsigned(g_settings.motion_blur),unsigned(g_settings.fsr),unsigned(g_settings.achievement_notifications),unsigned(g_settings.toad_casino),unsigned(g_settings.luigi_casino)) >= 0;
    for(unsigned i=0;i<binding_count;++i)
        write_ok=(std::fprintf(file,"key_bind_%u=%u\npad_bind_%u=%u\n",i,unsigned(g_settings.bindings.keys[i]),i,unsigned(g_settings.bindings.pad[i]))>=0) && write_ok;
    const bool close_ok = std::fclose(file) == 0;
    if (!write_ok || !close_ok) { std::remove(temporary); return false; }
#if defined(_WIN32)
    if (!MoveFileExA(temporary, filename, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        std::remove(temporary);
        return false;
    }
#else
    if (std::rename(temporary, filename) != 0) { std::remove(temporary); return false; }
#endif
    return true;
}

void video_set_settings(const VideoSettings &settings) {
    g_settings = settings;
    ++g_scanout_revision;
    if(g_editor_active)g_editor_redraw=true;
    clamp_settings(g_settings);
    audio_set_layout(g_settings.audio_layout);
    audio_set_remastered_music(g_settings.remastered_music);
    if(g_editor_map_ready)g_settings=minimap_visible_placement(g_settings,g_minimap_bounds);
    if (g_settings.target_fps != 60 && g_settings.target_fps != 120 &&
        g_settings.target_fps != 240) g_settings.target_fps = 60;
    rt_set_target_fps(g_settings.target_fps);
    texture_set_quality(g_settings.texture_quality);
    gpu_set_anisotropic_filtering(g_settings.anisotropic_filtering);
    // Render-target changes must never resize, move or restore the user's window.
    if (g_open) video_save_settings();
}

void video_cycle_resolution(VideoSettings &settings,int direction) {
    size_t index = 0;
    for (size_t i = 0; i < kResolutionPresets.size(); ++i) {
        if (settings.width == kResolutionPresets[i][0] &&
            settings.height == kResolutionPresets[i][1]) {
            index = (i + (direction<0?kResolutionPresets.size()-1:1)) % kResolutionPresets.size();
            goto found;
        }
    }
found:
    settings.width = kResolutionPresets[index][0];
    settings.height = kResolutionPresets[index][1];
}

uint16_t video_minimap_angle(uint16_t camera_heading) {
    if(!g_settings.minimap_rotate_with_player)return 0;
    if(g_settings.camera_mode==1) {
        // Free Camera changes the render view without changing the original
        // camera actor's heading. Both map layers use the last completed view.
        const auto camera=gx_display_camera();
        const float x=-camera.forward[0],z=-camera.forward[2];
        if(camera.owner && rt_frame()-camera.tick<=8 && x*x+z*z>0.0001f) {
            constexpr double turns_per_radian=65536.0/6.283185307179586;
            return static_cast<uint16_t>(std::lround(std::atan2(double(x),double(z))*turns_per_radian));
        }
    }
    return camera_heading;
}

void video_set_minimap_gameplay(bool active) {
    if (!active) video_set_cutscene_letter(false);
    if(!active && g_minimap_gameplay) {
        g_editor_map_ready=false;g_editor_background.clear();g_editor_cache_tick=~uint64_t(0);
    }
    g_minimap_gameplay = active;
}
void video_set_cannon_sight(bool active) {g_cannon_sight=active;}

void video_set_minimap_counters(bool active,unsigned stars,unsigned coins,unsigned lives,unsigned health,unsigned character) {
    g_minimap_counters={active,stars,coins,lives,health,character};
    if(const char *path=std::getenv("SM64DS_PC_HUD_CAPTURE")) {
        static FILE *file=nullptr;static MinimapCounters previous;static uint64_t tick=~uint64_t(0);
        if(!file && *path){file=std::fopen(path,"w");if(file)std::fputs("tick,active,stars,coins,lives,health,character,scale,map\n",file);}
        const auto now=rt_frame();
        if(file && (now>=tick+60 || tick==~uint64_t(0) || previous.active!=active || previous.stars!=stars || previous.coins!=coins || previous.lives!=lives || previous.health!=health || previous.character!=character)) {
            std::fprintf(file,"%llu,%u,%u,%u,%u,%u,%u,%u,%u\n",static_cast<unsigned long long>(now),unsigned(active),stars,coins,lives,health,character,g_settings.minimap_scale,unsigned(g_settings.minimap));std::fflush(file);
            previous=g_minimap_counters;tick=now;
        }
    }
}
void video_set_minimap_timer(bool active,unsigned elapsed_hundredths) {
    g_minimap_timer={active,std::min(elapsed_hundredths,599999u)};
}
void video_set_menu_focus(int left,int top,int right,int bottom) {
    g_focus_left=left;g_focus_top=top;g_focus_right=right;g_focus_bottom=bottom;
}
void video_set_minigame_unavailable(bool visible) {
    g_minigame_notice_until=visible?rt_frame()+150:0;
}
bool video_minimap_visible() {
    return g_settings.minimap && g_minimap_gameplay && !g_pause_screen &&
        !g_minigame_active && !g_credits_active && !g_cutscene_letter;
}
void video_set_cutscene_letter(bool active) {
    if(g_cutscene_letter!=active && std::getenv("SM64DS_PC_INTRO_TRACE"))
        std::fprintf(stderr,"[intro letter] tick=%llu active=%u\n",
            static_cast<unsigned long long>(rt_frame()),active?1u:0u);
    g_cutscene_letter = active;
    gpu_set_letter_overlay(active);
}
void video_set_dialogue_card_active(bool active, bool dark_text, bool choosing,
                                    DialogueCardBounds bounds) {
    g_dialogue_card_active = active;
    g_dialogue_card_dark_text = dark_text;
    g_dialogue_card_choosing = active && choosing;
    bounds.left=std::clamp(bounds.left,0,SCREEN_W);
    bounds.right=std::clamp(bounds.right,0,SCREEN_W);
    bounds.top=std::clamp(bounds.top,0,SCREEN_H);
    bounds.bottom=std::clamp(bounds.bottom,0,SCREEN_H);
    g_dialogue_card_bounds=bounds.left<bounds.right && bounds.top<bounds.bottom
        ? bounds : DialogueCardBounds{};
}

void video_set_course_clear_active(bool active) {
    g_course_clear_active=active;
}
void video_set_pause_screen(bool active, bool custom_settings) {
    if(active && !g_pause_screen && g_minimap_gameplay && g_gpu) {
        if(!gpu_readback_gameplay(g_editor_background,g_editor_width,g_editor_height))
            g_editor_background.clear();
    }
    g_pause_screen = active;g_hide_pause_objects = active && custom_settings;
}
void video_set_minimap_editor(bool enabled,unsigned selected_axis) {
    enabled=enabled && g_pause_screen && g_minimap_gameplay &&
        !g_editor_background.empty() && g_editor_map_ready;
    if(enabled!=g_editor_active) {
        if(enabled)std::fprintf(stderr,"[minimap editor] enter tick=%llu preview=%ux%u pos=%u,%u\n",
            static_cast<unsigned long long>(rt_frame()),g_editor_width,g_editor_height,g_settings.minimap_x,g_settings.minimap_y);
        if(!enabled && g_editor_drag.held)g_editor_suppress_pointer=true;
        if(g_editor_dirty) {
            g_editor_save_failed=!video_save_settings();
            if(!g_editor_save_failed)g_editor_dirty=false;
        }
        g_editor_drag.reset();g_editor_redraw=true;
    }
    if(g_editor_axis!=selected_axis)g_editor_redraw=true;
    g_editor_axis=selected_axis;g_editor_active=enabled;
}
bool video_minimap_editor_active() {return g_editor_active;}
bool video_bottom_objects_visible() { return !g_hide_pause_objects; }
bool video_pause_screen() { return g_pause_screen; }
void video_set_minigame_active(bool active) {
    g_star_select_active=false;
    g_minigame_active=active;
    if(active) { g_pause_screen=false;g_hide_pause_objects=false;g_minimap_gameplay=false; }
    const char *trace=std::getenv("SM64DS_PC_TRACE");
    if(trace && trace[0]=='1') { std::fprintf(stderr,"[video] minigame active=%d tick=%llu\n",active,static_cast<unsigned long long>(rt_frame()));std::fflush(stderr); }
}
void video_set_star_select_active(bool active) {
    video_set_minigame_active(active);g_star_select_active=active;
}
void video_set_credits_active(bool active) { g_credits_active=active; }
void video_set_game_over_active(bool active) {
    g_game_over_active=active;
    if(active) {
        g_pause_screen=false;g_hide_pause_objects=false;g_minimap_gameplay=false;
        g_dialogue_card_active=false;g_course_clear_active=false;
    }
}
bool video_dual_screen_active() { return (g_minigame_active || g_credits_active || g_game_over_active) && !g_pause_screen; }
bool video_widescreen_gameplay() {
    return g_gpu && g_minimap_gameplay && !g_pause_screen && !video_dual_screen_active() &&
        3u*g_settings.width>4u*g_settings.height;
}

void video_minimap_transparency_mask(const uint32_t *pixels, uint8_t *mask,
                                     uint32_t width, uint32_t height) {
    if (!pixels || !mask || width == 0 || height == 0) return;
    const size_t count = static_cast<size_t>(width) * height;
    std::fill(mask, mask + count, 0);
    for (size_t i = 0; i < count; ++i)
        if ((pixels[i] >> 24) == 0) mask[i] = 1;

    std::vector<uint32_t> border_colors;
    border_colors.reserve(static_cast<size_t>(width) * 2 + static_cast<size_t>(height) * 2);
    auto collect = [&](uint32_t x, uint32_t y) {
        const size_t i = static_cast<size_t>(y) * width + x;
        if ((pixels[i] >> 24) != 0) border_colors.push_back(pixels[i] & 0x00FFFFFFu);
    };
    for (uint32_t x = 0; x < width; ++x) {
        collect(x, 0);
        if (height > 1) collect(x, height - 1);
    }
    for (uint32_t y = 1; y + 1 < height; ++y) {
        collect(0, y);
        if (width > 1) collect(width - 1, y);
    }
    if (border_colors.empty()) return;

    std::sort(border_colors.begin(), border_colors.end());
    uint32_t border_color = border_colors[0];
    size_t best_count = 0;
    for (size_t begin = 0; begin < border_colors.size();) {
        size_t end = begin + 1;
        while (end < border_colors.size() && border_colors[end] == border_colors[begin]) ++end;
        if (end - begin > best_count) {
            border_color = border_colors[begin];
            best_count = end - begin;
        }
        begin = end;
    }
    // Avoid removing a background from ordinary imagery whose borders have
    // no clear, uniform fill color.
    if (best_count * 5 < border_colors.size() * 3) return;

    std::vector<uint32_t> pending;
    pending.reserve(count);
    auto enqueue = [&](uint32_t x, uint32_t y) {
        const size_t i = static_cast<size_t>(y) * width + x;
        if (mask[i] || (pixels[i] >> 24) == 0 ||
            (pixels[i] & 0x00FFFFFFu) != border_color) return;
        mask[i] = 1;
        pending.push_back(static_cast<uint32_t>(i));
    };
    for (uint32_t x = 0; x < width; ++x) {
        enqueue(x, 0);
        if (height > 1) enqueue(x, height - 1);
    }
    for (uint32_t y = 1; y + 1 < height; ++y) {
        enqueue(0, y);
        if (width > 1) enqueue(width - 1, y);
    }
    for (size_t cursor = 0; cursor < pending.size(); ++cursor) {
        const uint32_t i = pending[cursor];
        const uint32_t x = i % width, y = i / width;
        if (x > 0) enqueue(x - 1, y);
        if (x + 1 < width) enqueue(x + 1, y);
        if (y > 0) enqueue(x, y - 1);
        if (y + 1 < height) enqueue(x, y + 1);
    }
}

#if defined(_WIN32)
namespace {
struct PreparedScanout {
    bool geometry_visible=false;
    bool cache_gameplay=false;
    const uint32_t *foreground=nullptr;
    const uint32_t *map=nullptr;
    unsigned map_width=SCREEN_W,map_height=SCREEN_H;
    VideoSettings map_settings;
    const uint32_t *hud=nullptr;
    unsigned hud_width=0,hud_height=0;
    uint64_t hud_revision=0;
    bool dual_capture=false;
    bool map_mask_reused=false;
};

PreparedScanout prepare_scanout(bool dual,bool engine_a_on_top,const DualScreenLayout &screens) {
    const bool dialogue_card=(g_dialogue_card_active || g_course_clear_active) && !g_pause_screen && !g_minigame_active &&
        !g_cutscene_letter && !g_menu_open && !dual;
    const bool dialogue_cursor=dialogue_card && !g_course_clear_active && g_dialogue_card_choosing;
    const bool geometry_visible=!g_pause_screen && ppu_geometry_active();
    ppu_scanout(ENGINE_A,g_top,false,0x0f,nullptr,g_gpu && geometry_visible);
    ppu_scanout_obj(ENGINE_A,g_top,nullptr,dialogue_cursor?&g_dialogue_objects:nullptr);
    if(std::getenv("SM64DS_PC_BACKGROUND_TRACE")) {
        static bool observed=false;static uint32_t previous[5]{};
        const uint32_t values[]={static_cast<uint32_t>(io_read(0x04000000,4)),
            static_cast<uint32_t>(io_read(0x04000008,2)),
            static_cast<uint32_t>(io_read(0x04000350,4)),
            static_cast<uint32_t>(io_read(0x05000000,2)),unsigned(geometry_visible)};
        if(!observed || std::memcmp(previous,values,sizeof(values))) {
            observed=true;std::memcpy(previous,values,sizeof(values));
            std::fprintf(stderr,"[native background] tick=%llu display=%08x bg0=%04x clear=%08x palette0=%04x geometry=%u\n",
                static_cast<unsigned long long>(rt_frame()),values[0],values[1],values[2],values[3],values[4]);
        }
    }
    uint8_t foreground_mask=ppu_backgrounds_above_3d();
    ppu_scanout(ENGINE_A,g_foreground,true,foreground_mask);
    // A 3D minigame can place score/instruction sprites on engine A. Compose
    // sprites that win against BG0 after the separate 3D image has been drawn.
    const bool minigame_front_sprites = g_minigame_active && geometry_visible;
    if (minigame_front_sprites) {
        const unsigned geometry_priority = static_cast<unsigned>(io_read(0x04000008, 2)) & 3u;
        ppu_scanout_obj(ENGINE_A, g_foreground, nullptr, nullptr, geometry_priority);
    }
    const bool dark_text=!g_course_clear_active && g_dialogue_card_dark_text;
    const auto &dialogue_bounds=g_course_clear_active?kCourseClearCard:g_dialogue_card_bounds;
    if(dialogue_card && g_gpu) dialogue_card_on_foreground(g_foreground,dialogue_bounds,dark_text);
    if(dialogue_cursor) {
        // The gameplay composite uses a separate 2D foreground over 3D. Keep
        // the original choice sprite there without duplicating the stage HUD.
        for(int y=dialogue_bounds.top;y<dialogue_bounds.bottom;++y)
            for(int x=dialogue_bounds.left;x<dialogue_bounds.right;++x)
                if(const auto pixel=g_dialogue_objects.px[y][x])g_foreground.px[y][x]=pixel;
    }
    if (!g_gpu && geometry_visible) {
        gx_render(g_top);
        if(dialogue_card) dialogue_card_on_scene(g_top,dialogue_bounds,dark_text);
        for(int y=0;y<SCREEN_H;++y)for(int x=0;x<SCREEN_W;++x)
            if(g_foreground.px[y][x]>>24)g_top.px[y][x]=g_foreground.px[y][x];
    }
    const bool map_gameplay=g_minimap_gameplay && !g_pause_screen && !dual;
    const bool cache_gameplay=map_gameplay && geometry_visible && g_editor_cache_tick!=rt_frame();
    const auto map_view=map_gameplay?ppu_minimap_view():PpuMinimapView{};
    static std::array<uint8_t,SCREEN_W*SCREEN_H> live_bg3;
    auto *full_visible_bg3=map_view.key?live_bg3.data():nullptr;
    const uint32_t capture_control=static_cast<uint32_t>(io_read(0x04000064,4));
    const uint16_t capture_banks=static_cast<uint16_t>(io_read(0x04000242,2));
    const uint32_t sub_display=static_cast<uint32_t>(io_read(0x04001000,4));
    const bool dual_capture=dual && g_minigame_active && !g_star_select_active &&
        screen_dual_capture_active(capture_control,capture_banks,sub_display,engine_a_on_top);
    if(dual_capture) {
        // The sub engine displays the captured camera through BG2 or a
        // full-screen grid of bitmap OBJs. Scan only layers in front of that
        // opaque priority-zero image so it can be cached at native resolution.
        uint8_t front_mask=0;
        if(engine_a_on_top) for(unsigned bg=0;bg<2;++bg)
            if((io_read(0x04001008+bg*2,2)&3u)==0)front_mask|=uint8_t(1u<<bg);
        ppu_scanout(ENGINE_B,g_bottom,true,front_mask);
        if(engine_a_on_top && video_bottom_objects_visible())ppu_scanout_obj(ENGINE_B,g_bottom,nullptr,nullptr,0);
    } else {
        ppu_scanout(ENGINE_B,g_bottom,true,0x0f,full_visible_bg3);
        if(video_bottom_objects_visible())ppu_scanout_obj(ENGINE_B,g_bottom,full_visible_bg3);
    }
    if(const char *trace=std::getenv("CODEX_TRAMPOLINE_TRACE")) {
        static unsigned samples=0;
        if(trace[0] && dual && (capture_control&0x80000000u) && (++samples<=8 || samples%120==0))
            std::fprintf(stderr,"[native dual capture] tick=%llu active=%u top=%u control=%08x banks=%04x sub=%08x\n",
                static_cast<unsigned long long>(rt_frame()),unsigned(dual_capture),unsigned(engine_a_on_top),
                capture_control,capture_banks,sub_display);
    }
    if(dual && g_minigame_active && rt_frame()<g_minigame_notice_until)
        draw_minigame_unavailable(engine_a_on_top?g_top:g_bottom);
    if(g_focus_left>=0) {
        auto draw_focus=[&](Framebuffer &frame) {
            draw_menu_focus(frame,g_focus_left,g_focus_top,g_focus_right,g_focus_bottom);
        };
        if(engine_a_on_top)draw_focus(g_bottom);
        else {draw_focus(g_top);draw_focus(g_foreground);foreground_mask|=1;}
    }

    if(g_star_select_active) {
        star_select_overlay(g_bottom,g_foreground);foreground_mask|=1;
        if(!g_gpu)star_select_overlay(g_bottom,g_top);
    }
    // The software fallback uses the same physical-display history at the
    // reference raster size. GPU backends keep their own full-size textures.
    static Framebuffer captured[2];
    static bool captured_valid[2]={false,false};
    if(dual_capture && !g_gpu) {
        const unsigned active=engine_a_on_top?0u:1u, other=active^1u;
        captured[active]=g_top;captured_valid[active]=true;
        for(unsigned y=0;y<SCREEN_H;++y)for(unsigned x=0;x<SCREEN_W;++x) {
            const uint32_t previous=captured_valid[other]?captured[other].px[y][x]:0xff000000u;
            g_bottom.px[y][x]=dialogue_card_color(previous,g_bottom.px[y][x]);
        }
    } else {
        captured_valid[0]=captured_valid[1]=false;
    }
    const Framebuffer &main_view = g_pause_screen && !dual ? g_bottom : g_top;
    g_output.assign(&main_view.px[0][0], &main_view.px[0][0] + SCREEN_W * SCREEN_H);
    g_output_width=SCREEN_W;g_output_height=SCREEN_H;
    if(cache_gameplay) {
        g_editor_map_full=g_bottom;
        if(map_view.key)g_editor_bg3_full=live_bg3;
        auto *hidden_visible_bg3=map_view.key?g_editor_bg3_hidden.data():nullptr;
        ppu_scanout(ENGINE_B,g_editor_map,true,0x0b,hidden_visible_bg3);
        ppu_scanout_obj(ENGINE_B,g_editor_map,hidden_visible_bg3);
        g_editor_map_view=map_view;
        g_editor_map_ready=true;
        if(!g_gpu) {
            g_editor_background=g_output;g_editor_width=SCREEN_W;g_editor_height=SCREEN_H;
        }
        g_editor_cache_tick=rt_frame();
    }
    if(dual && !g_gpu) {
        screen_compose(engine_a_on_top?g_top:g_bottom,engine_a_on_top?g_bottom:g_top,
                       screens,g_settings.width,g_settings.height,g_output);
        g_output_width=g_settings.width;g_output_height=g_settings.height;
    }
    static std::array<uint32_t,SCREEN_W*SCREEN_H> gpu_map_pixels;
    static std::vector<uint32_t> packed_minimap;
    const uint32_t *map_pixels=nullptr;
    unsigned map_width=SCREEN_W,map_height=SCREEN_H;
    static std::vector<uint32_t> gpu_hud_pixels;
    MinimapHudBounds hud_map_bounds{};
    VideoSettings map_settings=minimap_visible_placement(g_settings,g_minimap_bounds);
    bool map_mask_reused=false;

    if (video_minimap_visible()) {
        const bool use_pack=ppu_minimap_pack_ready(map_view,g_gpu && g_settings.texture_quality==TextureQuality::Upscaled);
        const uint8_t *visible_bg3=full_visible_bg3;
        const Framebuffer *map = &g_bottom;
        if(g_settings.minimap_hide_touch_target && cache_gameplay) {
            map=&g_editor_map;
            visible_bg3=g_editor_bg3_hidden.data();
        } else if(g_settings.minimap_hide_touch_target) {
            // Gameplay BG2 is the independent touch-control target; BG3 is
            // the map. Filter the overlay scanout only, leaving raw DS output
            // and the input registers untouched. Other screens keep all layers.
            ppu_scanout(ENGINE_B,g_minimap,true,0x0b,use_pack?live_bg3.data():nullptr);
            ppu_scanout_obj(ENGINE_B,g_minimap,use_pack?live_bg3.data():nullptr);
            map = &g_minimap;
        }
        // The mask and bounds depend solely on the source pixels. If the
        // map did not change, avoid another border flood fill and GPU map
        // alpha conversion. Geometry, opacity and placement remain live.
        static Framebuffer masked_source;
        static std::array<uint8_t, SCREEN_W * SCREEN_H> transparent{};
        static MinimapHudBounds masked_bounds{};
        static bool mask_ready=false;
        static unsigned converted_opacity=256;
        map_mask_reused=mask_ready && !std::memcmp(masked_source.px,map->px,sizeof(map->px));
        if(!map_mask_reused) {
            masked_source=*map;
            video_minimap_transparency_mask(&map->px[0][0], transparent.data(),SCREEN_W,SCREEN_H);
            masked_bounds=minimap_visible_bounds(transparent.data(),SCREEN_W,SCREEN_H);
            mask_ready=true;
            converted_opacity=256;
        }
        hud_map_bounds=masked_bounds;
        g_minimap_bounds=hud_map_bounds;
        map_settings=minimap_visible_placement(g_settings,hud_map_bounds);
        if (g_gpu) {
            if(converted_opacity!=g_settings.minimap_opacity) {
                for (size_t i=0;i<gpu_map_pixels.size();++i) {
                    const uint32_t pixel=(&map->px[0][0])[i];
                    const uint32_t alpha=transparent[i]?0:((pixel>>24)*g_settings.minimap_opacity/255);
                    gpu_map_pixels[i]=(pixel&0x00ffffffu)|(alpha<<24);
                }
                converted_opacity=g_settings.minimap_opacity;
            }
            map_pixels=gpu_map_pixels.data();
            if(use_pack) {
                map_width=std::max(1u,(g_settings.width*g_settings.minimap_scale+500u)/1000);
                map_height=std::max(1u,(g_settings.height*g_settings.minimap_scale+500u)/1000);
                ppu_minimap_pack_draw(map_view,map_pixels,visible_bg3,map_width,map_height,packed_minimap);
                map_pixels=packed_minimap.data();
            }
        }
        const int map_w = std::max(1, SCREEN_W * g_settings.minimap_scale / 1000);
        const int map_h = std::max(1, map_w * SCREEN_H / SCREEN_W);
        const int left = std::min(SCREEN_W - 1, SCREEN_W * map_settings.minimap_x / 1000);
        const int top = std::min(SCREEN_H - 1, SCREEN_H * map_settings.minimap_y / 1000);
        const int draw_w = std::min(map_w, SCREEN_W - left);
        const int draw_h = std::min(map_h, SCREEN_H - top);
        for (int y = 0; y < draw_h; ++y) {
            const int sy = y * SCREEN_H / map_h;
            for (int x = 0; x < draw_w; ++x) {
                const int sx = x * SCREEN_W / map_w;
                if (transparent[sy * SCREEN_W + sx]) continue;
                uint32_t &dst = g_output[static_cast<size_t>(top + y) * SCREEN_W + left + x];
                blend_minimap(&dst, map->px[sy][sx], g_settings.minimap_opacity);
            }
        }
        if (const char *trace = std::getenv("SM64DS_PC_TRACE_MINIMAP")) {
            static bool reported = false;
            if (!reported && trace[0] && trace[0] != '0' && rt_frame() >= 5000) {
                size_t transparent_pixels = 0;
                for (uint8_t value : transparent) transparent_pixels += value != 0;
                const int sample_x = std::min(SCREEN_W - 1, left + draw_w / 2);
                const int sample_y = std::min(SCREEN_H - 1, top + draw_h / 2);
                const int source_x = (sample_x - left) * SCREEN_W / map_w;
                const int source_y = (sample_y - top) * SCREEN_H / map_h;
                std::fprintf(stderr,
                    "[minimap trace] tick=%llu enabled=%d opacity=%u scale=%u pos=%u,%u size=%dx%d transparent=%zu sample_mask=%u src=%08x dst=%08x\n",
                    static_cast<unsigned long long>(rt_frame()),
                    g_settings.minimap, g_settings.minimap_opacity,
                    g_settings.minimap_scale, g_settings.minimap_x, g_settings.minimap_y,
                    draw_w, draw_h, transparent_pixels,
                    transparent[source_y * SCREEN_W + source_x],
                    map->px[source_y][source_x],
                    g_output[static_cast<size_t>(sample_y) * SCREEN_W + sample_x]);
                std::fflush(stderr);
                reported = true;
            }
        }
    }

    const bool hud_visible=g_minimap_counters.active && !g_pause_screen && !dual &&
        !g_minigame_active && !g_cutscene_letter;
    const bool sight_visible=g_cannon_sight && g_minimap_gameplay && !g_pause_screen && !dual &&
        !g_minigame_active && !g_cutscene_letter;
    const unsigned achievement_phase=achievement_banner_phase(rt_frame(),
        g_minimap_gameplay && !g_pause_screen && !dual && !g_minigame_active &&
        !g_cutscene_letter && !g_dialogue_card_active && !g_course_clear_active && !g_menu_open,
        g_settings.achievement_notifications);
    const bool overlay_visible=hud_visible || sight_visible || achievement_phase;
    const unsigned hud_width=g_gpu?g_settings.width:SCREEN_W;
    const unsigned hud_height=g_gpu?g_settings.height:SCREEN_H;
    static std::array<uint32_t,22> previous_hud_key{};
    static bool have_hud_key=false;
    static uint64_t hud_revision=0;
    const std::array<uint32_t,22> hud_key{{
        unsigned(hud_visible),unsigned(sight_visible),hud_width,hud_height,map_settings.minimap_x,map_settings.minimap_y,
        g_settings.minimap_scale,g_minimap_counters.stars,g_minimap_counters.coins,
        g_minimap_counters.lives,g_minimap_counters.health,g_minimap_counters.character,
        hud_map_bounds.left,hud_map_bounds.top,hud_map_bounds.right,hud_map_bounds.bottom,
        unsigned(g_minimap_timer.active),g_minimap_timer.hundredths,texture_replacement_epoch(),minimap_hud_art_revision(),achievement_phase,
        achievement_phase?achievement_banner_id():0}};
    if(!have_hud_key||hud_key!=previous_hud_key) {
        previous_hud_key=hud_key;have_hud_key=true;
        if(++hud_revision==0)++hud_revision;
        if(overlay_visible) {
            gpu_hud_pixels.resize(size_t(hud_width)*hud_height);
            minimap_hud_build(gpu_hud_pixels.data(),hud_width,hud_height,map_settings,hud_visible,
                g_minimap_counters.stars,g_minimap_counters.coins,g_minimap_counters.lives,
                g_minimap_counters.health,g_minimap_counters.character,hud_map_bounds,
                g_minimap_timer.active,g_minimap_timer.hundredths);
            if(sight_visible)cannon_sight_build(gpu_hud_pixels.data(),hud_width,hud_height,g_settings.texture_quality);
            if(achievement_phase)achievement_draw_banner(gpu_hud_pixels.data(),hud_width,hud_height,achievement_phase);
        } else gpu_hud_pixels.clear();
    }
    if(!g_gpu&&overlay_visible)
        minimap_hud_blend(g_output.data(),gpu_hud_pixels.data(),SCREEN_W,SCREEN_H);
    if(const char *path=std::getenv("SM64DS_PC_CANNON_SIGHT_TRACE")) {
        static FILE *file=nullptr;static int previous=-1;static unsigned pw=0,ph=0;
        if(!file){file=std::fopen(path,"w");if(file)std::fputs("tick,visible,width,height,center_x,center_y\n",file);}
        if(file && (previous!=int(sight_visible)||pw!=hud_width||ph!=hud_height)){
            std::fprintf(file,"%llu,%u,%u,%u,%u,%u\n",static_cast<unsigned long long>(rt_frame()),
                unsigned(sight_visible),hud_width,hud_height,hud_width/2,hud_height/2);std::fflush(file);
            previous=int(sight_visible);pw=hud_width;ph=hud_height;
        }
    }
    if(const char *trace=std::getenv("SM64DS_PC_MINIMAP_COUNTERS_TRACE")) {
        static bool reported=false;
        if(!reported&&trace[0]&&trace[0]!='0'&&rt_frame()>=1800&&hud_visible) {
            std::fprintf(stderr,"[minimap counters] tick=%llu stars=%u coins=%u lives=%u scale=%u enabled=%d\n",
                static_cast<unsigned long long>(rt_frame()),g_minimap_counters.stars,
                g_minimap_counters.coins,g_minimap_counters.lives,g_settings.minimap_scale,int(g_settings.minimap));
            std::fflush(stderr);reported=true;
        }
    }

    return {geometry_visible,cache_gameplay,(foreground_mask || minigame_front_sprites)?&g_foreground.px[0][0]:nullptr,
        map_pixels,map_width,map_height,map_settings,
        overlay_visible?gpu_hud_pixels.data():nullptr,hud_width,hud_height,hud_revision,dual_capture,map_mask_reused};
}
}  // namespace
#endif

bool video_present_frame() {
#if defined(_WIN32)
    if (!g_window || !g_open) return false;
    static const char *profile_path=std::getenv("SM64DS_PC_GPU_PROFILE");
    const auto video_start=profile_path?std::chrono::steady_clock::now():std::chrono::steady_clock::time_point{};
    if(!g_forced_software && (g_active_renderer!=g_settings.renderer || g_active_fsr!=fsr_requested())) {
        gpu_close();
        ++g_scanout_revision;
        open_requested_renderer();
    }

    MSG message{};
    while (PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE)) {
        if (message.message == WM_QUIT) {
            g_open = false;
            return false;
        }
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    if (!g_open) return false;

    const bool menu_pressed = (GetAsyncKeyState(VK_F1) & 0x8000) != 0;
    if (menu_pressed && !g_menu_was_pressed) g_menu_open = !g_menu_open;
    g_menu_was_pressed = menu_pressed;
    if((g_mouse_camera_drag || g_mouse_camera_dx || g_mouse_camera_dy) &&
       !mouse_camera_context()) clear_mouse_camera_drag();
    if (g_menu_open) {
        VideoSettings s = video_get_settings();
        if (GetAsyncKeyState('M') & 1) { s.minimap = !s.minimap; video_set_settings(s); }
        if (GetAsyncKeyState('O') & 1) { s.minimap_rotate_with_player = !s.minimap_rotate_with_player; video_set_settings(s); }
        if (GetAsyncKeyState('V') & 1) { s.minimap_hide_touch_target = !s.minimap_hide_touch_target; video_set_settings(s); }
        if (GetAsyncKeyState('R') & 1) {
            video_cycle_resolution(s);
            video_set_settings(s);
        }
        if (GetAsyncKeyState('F') & 1) {
            s.target_fps = s.target_fps == 60 ? 120 : s.target_fps == 120 ? 240 : 60;
            video_set_settings(s);
        }
        if (GetAsyncKeyState('H') & 1) {
            s.upscale_2d = !s.upscale_2d;
            video_set_settings(s);
        }
        if (GetAsyncKeyState('L') & 1) {
            s.minigame_layout=screen_layout_step(s.minigame_layout,1);
            video_set_settings(s);
        }
        if (GetAsyncKeyState('T') & 1) {
            s.texture_quality = texture_cycle_quality(s.texture_quality);
            video_set_settings(s);
        }
        if (GetAsyncKeyState(VK_OEM_MINUS) & 1) {
            s.minimap_opacity = static_cast<uint8_t>(s.minimap_opacity > 16 ? s.minimap_opacity - 16 : 0);
            video_set_settings(s);
        }
        if (GetAsyncKeyState(VK_OEM_PLUS) & 1) {
            s.minimap_opacity = static_cast<uint8_t>(std::min(255, s.minimap_opacity + 16));
            video_set_settings(s);
        }
        if (GetAsyncKeyState(VK_OEM_4) & 1) {
            s.minimap_scale = static_cast<uint16_t>(s.minimap_scale > 10 ? s.minimap_scale - 10 : 100);
            video_set_settings(s);
        }
        if (GetAsyncKeyState(VK_OEM_6) & 1) {
            s.minimap_scale = static_cast<uint16_t>(std::min(500, s.minimap_scale + 10));
            video_set_settings(s);
        }
        const uint16_t max_x=minimap_position_limit(s.minimap_scale,g_minimap_bounds.right);
        const uint16_t max_y=minimap_position_limit(s.minimap_scale,g_minimap_bounds.bottom);
        if (GetAsyncKeyState(VK_LEFT) & 1) {
            s.minimap_x = static_cast<uint16_t>(s.minimap_x > 10 ? s.minimap_x - 10 : 0);
            video_set_settings(s);
        }
        if (GetAsyncKeyState(VK_RIGHT) & 1) {
            s.minimap_x = static_cast<uint16_t>(std::min<unsigned>(max_x, s.minimap_x + 10));
            video_set_settings(s);
        }
        if (GetAsyncKeyState(VK_UP) & 1) {
            s.minimap_y = static_cast<uint16_t>(s.minimap_y > 10 ? s.minimap_y - 10 : 0);
            video_set_settings(s);
        }
        if (GetAsyncKeyState(VK_DOWN) & 1) {
            s.minimap_y = static_cast<uint16_t>(std::min<unsigned>(max_y, s.minimap_y + 10));
            video_set_settings(s);
        }
    }

    POINT cursor{};
    bool have_cursor = GetCursorPos(&cursor) && ScreenToClient(g_window, &cursor);
    RECT touch_area{};
    GetClientRect(g_window, &touch_area);
    const int touch_w = std::max(1L, touch_area.right - touch_area.left);
    const int touch_h = std::max(1L, touch_area.bottom - touch_area.top);
    const bool dual=video_dual_screen_active();
    const auto screens=g_credits_active?credits_layout(g_settings.width,g_settings.height):
        g_game_over_active?screen_layout(MinigameLayout::TopBottom,g_settings.width,g_settings.height):
        g_star_select_active?star_select_layout(g_settings.width,g_settings.height):
        screen_layout(g_settings.minigame_layout,g_settings.width,g_settings.height);
    const auto output_area=dual?screen_fit(g_settings.width,g_settings.height,{0,0,touch_w,touch_h}):ScreenRect{0,0,touch_w,touch_h};
    bool pointer_down=GetForegroundWindow()==g_window && (GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0;
    // Isolated QA supplies displayed canvas positions to the same client-space
    // inverse mapping as a mouse; no DS touch registers or scene fields forced.
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    const bool scripted=automation && !std::strcmp(automation,"1");
    const char *pointer_schedule=scripted && dual?
        std::getenv(g_star_select_active?"SM64DS_PC_TEST_STAR_SELECT_POINTER":"SM64DS_PC_TEST_CLIENT_POINTER"):nullptr;
    if(pointer_schedule) {
        const char *segment=pointer_schedule;
        pointer_down=false;have_cursor=true;
        while(segment && *segment) {
            unsigned long long first=0,last=0;int x=0,y=0,count=0;
            if(std::sscanf(segment,"%llu:%llu:%d:%d%n",&first,&last,&x,&y,&count)==4 && count>0 &&
               (!segment[count] || segment[count]==',') && rt_frame()>=first && rt_frame()<last &&
               x>=0 && y>=0 && (!g_star_select_active || (x<256 && y<192))) {
                if(g_star_select_active) {
                    const int ix=screens.top.x+screens.top.width*x/256;
                    const int iy=screens.top.y+screens.top.height*y/192;
                    cursor.x=output_area.x+int(int64_t(ix)*output_area.width/g_settings.width);
                    cursor.y=output_area.y+int(int64_t(iy)*output_area.height/g_settings.height);
                } else cursor={x,y};
                pointer_down=true;break;
            }
            const char *next=std::strchr(segment,',');segment=next?next+1:nullptr;
        }
    }
    // POWCNT1 bit15 routes engine A to the physical top screen; minigame
    // pause interfaces can swap it onto the touch screen.
    const bool engine_a_on_top=g_star_select_active || (io_read(0x04000304,2)&0x8000)!=0;
    uint16_t touch_x=0,touch_y=0;
    const ScreenRect touch_rect=dual?screens.bottom:ScreenRect{0,0,int(g_settings.width),int(g_settings.height)};
    const bool touch_inside=output_area.width>0 && output_area.height>0 &&
        cursor.x>=output_area.x && cursor.y>=output_area.y &&
        cursor.x<output_area.x+output_area.width && cursor.y<output_area.y+output_area.height &&
        (g_star_select_active?
            star_select_touch(screens.top,int(int64_t(cursor.x-output_area.x)*g_settings.width/output_area.width),
                int(int64_t(cursor.y-output_area.y)*g_settings.height/output_area.height),touch_x,touch_y):
            screen_touch(touch_rect,int(int64_t(cursor.x-output_area.x)*g_settings.width/output_area.width),
                int(int64_t(cursor.y-output_area.y)*g_settings.height/output_area.height),touch_x,touch_y));
    if(!(GetAsyncKeyState(VK_LBUTTON)&0x8000))g_editor_suppress_pointer=false;
    const bool touch_down=!g_menu_open && !g_editor_suppress_pointer && have_cursor && touch_inside && pointer_down;
    input_set_touch(touch_down,touch_x,touch_y);
    if(pointer_schedule)
        input_test_pointer(touch_down,touch_x,touch_y);
    if(g_star_select_active || pointer_schedule)if(const char *path=std::getenv(g_star_select_active?
        "SM64DS_PC_STAR_SELECT_POINTER_TRACE":"SM64DS_PC_CLIENT_POINTER_TRACE")) {
        static FILE *files[2]{};
        auto &file=files[g_star_select_active];
        if(!file){file=std::fopen(path,"w");if(file)std::fputs("tick,client_x,client_y,inside,down,ds_x,ds_y\n",file);}
        if(file&&pointer_down){std::fprintf(file,"%llu,%ld,%ld,%u,%u,%u,%u\n",static_cast<unsigned long long>(rt_frame()),cursor.x,cursor.y,unsigned(touch_inside),unsigned(pointer_down),unsigned(touch_x),unsigned(touch_y));std::fflush(file);}
    }

    if(g_editor_active) {
        input_set_touch(false,0,0);
        bool down=have_cursor && GetForegroundWindow()==g_window && (GetAsyncKeyState(VK_LBUTTON)&0x8000);
        int x=int(int64_t(cursor.x)*1000/touch_w),y=int(int64_t(cursor.y)*1000/touch_h);
        if(const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY"))if(automation[0]=='1') {
            // Normalized pointer segments exercise the production drag logic;
            // release outside each interval, independent of host presentation.
            down=false;
            const char *segment=std::getenv("SM64DS_PC_TEST_MINIMAP_DRAG");
            while(segment && *segment) {
                unsigned long long begin=0,end=0;int x0=0,y0=0,x1=0,y1=0,count=0;
                if(std::sscanf(segment,"%llu:%llu:%d:%d:%d:%d%n",&begin,&end,&x0,&y0,&x1,&y1,&count)==6 &&
                   count>0 && (!segment[count] || segment[count]==',') && end>begin+1 &&
                   rt_frame()>=begin && rt_frame()<end &&
                   x0>=-3000 && x0<=3000 && y0>=-3000 && y0<=3000 &&
                   x1>=-3000 && x1<=3000 && y1>=-3000 && y1<=3000) {
                    down=true;
                    x=x0+int((int64_t(x1)-x0)*int64_t(rt_frame()-begin)/int64_t(end-begin-1));
                    y=y0+int((int64_t(y1)-y0)*int64_t(rt_frame()-begin)/int64_t(end-begin-1));
                    break;
                }
                const char *next=std::strchr(segment,',');segment=next?next+1:nullptr;
            }
        }
        update_minimap_drag(down,x,y);
        if(g_editor_redraw)render_minimap_editor();
        HDC dc=GetDC(g_window);if(!dc)return false;
        BITMAPINFO bmi{};bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth=g_output_width;bmi.bmiHeader.biHeight=-LONG(g_output_height);
        bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;bmi.bmiHeader.biCompression=BI_RGB;
        SetStretchBltMode(dc,COLORONCOLOR);
        StretchDIBits(dc,0,0,touch_w,touch_h,0,0,g_output_width,g_output_height,g_output.data(),&bmi,DIB_RGB_COLORS,SRCCOPY);
        ReleaseDC(g_window,dc);capture_framebuffer_if_requested();
        return true;
    }

    const int width = touch_w, height = touch_h;
    if(const char *path=std::getenv("SM64DS_PC_WINDOW_CAPTURE")) {
        static FILE *file=nullptr;static long previous[11]{};static bool observed=false;
        RECT bounds{};GetWindowRect(g_window,&bounds);
        const long state[]={long(g_settings.width),long(g_settings.height),width,height,
            bounds.left,bounds.top,bounds.right,bounds.bottom,IsZoomed(g_window)?1L:0L,dual?1L:0L,long(g_settings.minigame_layout)};
        if(!observed || std::memcmp(state,previous,sizeof(state))) {
            observed=true;std::memcpy(previous,state,sizeof(state));
            if(!file){file=std::fopen(path,"w");if(file)std::fputs("tick,internal_width,internal_height,client_width,client_height,left,top,right,bottom,maximized,dual,layout\n",file);}
            if(file){std::fprintf(file,"%llu",static_cast<unsigned long long>(rt_frame()));for(long value:state)std::fprintf(file,",%ld",value);std::fputc('\n',file);std::fflush(file);}
        }
    }

    const bool motion_gameplay=g_minimap_gameplay && !g_pause_screen && !g_editor_active &&
        !g_menu_open && !g_cutscene_letter && !g_dialogue_card_active && !g_course_clear_active && !g_cannon_sight;
    static const bool bypass_reuse=[] {
        const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
        const char *disabled=std::getenv("SM64DS_PC_TEST_DISABLE_SCANOUT_REUSE");
        return automation && automation[0]=='1' && disabled && disabled[0]=='1';
    }();
    static PreparedScanout prepared;
    static uint64_t prepared_tick=0,prepared_revision=0;
    static bool reusable=false;
    const bool allow_reuse=g_gpu && motion_gameplay && !dual && !bypass_reuse;
    const bool reuse=allow_reuse && reusable && rt_presentation_phase()>0 &&
        prepared_tick==rt_frame() && prepared_revision==g_scanout_revision;
    const auto prepare_start=profile_path?std::chrono::steady_clock::now():video_start;
    if(!reuse) {
        prepared=prepare_scanout(dual,engine_a_on_top,screens);
        prepared_tick=rt_frame();
        prepared_revision=g_scanout_revision;
        reusable=allow_reuse && prepared.geometry_visible;
    }
    const Framebuffer &main_view = g_pause_screen && !dual ? g_bottom : g_top;

    if (g_gpu) {
        const auto submit_start=profile_path?std::chrono::steady_clock::now():video_start;
        if (!gpu_render(main_view,prepared.map,prepared.map_settings,prepared.geometry_visible,prepared.foreground,
                        dual?&screens:nullptr,dual?&g_bottom:nullptr,engine_a_on_top,prepared.cache_gameplay && !reuse,
                        prepared.hud,prepared.hud_width,prepared.hud_height,prepared.hud_revision,motion_gameplay,
                        prepared.map_width,prepared.map_height,prepared.dual_capture) ||
            !gpu_present(width,height,dual)) {
            g_gpu=gpu_recover_presentation(g_window);
            ++g_scanout_revision;
            if(g_gpu)gpu_set_anisotropic_filtering(g_settings.anisotropic_filtering);
            texture_set_backend(g_gpu?TextureBackend::NativeGpu:TextureBackend::SoftwareReference);
            std::fprintf(stderr,"[video] native GPU presentation failed; %s on the next frame\n",
                         g_gpu?"restored native D3D11 without FSR":"using DS software rendering");
            return true;
        }
        if(profile_path && profile_path[0]) {
            static FILE *profile=nullptr;
            if(!profile) {
                profile=std::fopen(profile_path,"wb");
                if(profile)std::fputs("tick,render_cpu_us,render_present_us,hashed_texels,upload_bytes,uploads,identity_uses,cache_hits,metadata_calls,metadata_texels,cache_bytes,cache_budget,evictions,replacement_attempts,replacement_uploads,staging_peak_bytes,gx_cache_bytes,motion_blur_applied,presentation_phase,camera_prediction,camera_predicted_triangles,video_pre_submit_us,scanout_prepare_us,scanout_reused,video_start_monotonic_us,fog_reference,fog_reference_us,map_mask_reused\n",profile);
            }
            if(profile) {
                const auto stats=gpu_frame_stats();const auto work=texture_pixel_work_reset();
                const auto total=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-submit_start).count();
                std::fprintf(profile,"%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%u,%.4f,%.4f,%u,%llu,%llu,%u,%lld,%u,%llu,%u\n",
                    static_cast<unsigned long long>(rt_frame()),stats.cpu_us,static_cast<unsigned long long>(total),
                    stats.hash_texels,stats.upload_bytes,stats.uploads,stats.identity_uses,stats.cache_hits,work.calls,work.texels,stats.cache_bytes,stats.cache_budget,stats.evictions,
                    stats.replacement_attempts,stats.replacement_uploads,stats.staging_peak_bytes,gx_texture_cache_bytes(),
                    unsigned(stats.motion_blur_applied),double(rt_presentation_phase()),double(stats.camera_prediction),
                    stats.camera_predicted_triangles,
                    static_cast<unsigned long long>(std::chrono::duration_cast<std::chrono::microseconds>(submit_start-video_start).count()),
                    static_cast<unsigned long long>(std::chrono::duration_cast<std::chrono::microseconds>(submit_start-prepare_start).count()),
                    unsigned(reuse),
                    static_cast<long long>(std::chrono::duration_cast<std::chrono::microseconds>(video_start.time_since_epoch()).count()),
                    unsigned(stats.fog_reference),static_cast<unsigned long long>(stats.fog_reference_us),
                    unsigned(!reuse && prepared.map_mask_reused));
                if(rt_frame()%120==0)std::fflush(profile);
            }
        }
        if (g_menu_open) {
            HDC menu_dc=GetDC(g_window);
            if (menu_dc) { draw_settings_menu(menu_dc);ReleaseDC(g_window,menu_dc); }
        }
        capture_framebuffer_if_requested();
        return true;
    }

    HDC dc = GetDC(g_window);
    if (!dc) return false;
    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = g_output_width;
    bmi.bmiHeader.biHeight = -static_cast<LONG>(g_output_height);
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    // COLORONCOLOR maps source pixels directly to integer-sized output blocks,
    // keeping DS HUD and minigame sprite edges crisp. HALFTONE remains the
    // default smooth scaler for the combined 3D/2D frame.
    SetStretchBltMode(dc, g_settings.upscale_2d ? COLORONCOLOR : HALFTONE);
    if(dual) { RECT black{0,0,width,height};FillRect(dc,&black,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH))); }
    StretchDIBits(dc, output_area.x, output_area.y, output_area.width, output_area.height, 0, 0, g_output_width, g_output_height,
                  g_output.data(), &bmi, DIB_RGB_COLORS, SRCCOPY);
    draw_settings_menu(dc);
    ReleaseDC(g_window, dc);
    capture_framebuffer_if_requested();
    return true;
#else
    return false;
#endif
}

}  // namespace ntr

extern "C" void pc_cutscene_letter_state(int active) {
    ntr::video_set_cutscene_letter(active != 0);
}
