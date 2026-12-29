#include "ntr/video.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
namespace {
int failures;
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);++failures;} }while(0)
}
int main() {
    using namespace ntr;
    const auto resized=screen_fit(1280,720,{0,0,1000,1000});
    CHECK(resized.x==0 && resized.y==219 && resized.width==1000 && resized.height==562);
    Framebuffer top{},bottom{};
    for(unsigned y=0;y<SCREEN_H;++y) for(unsigned x=0;x<SCREEN_W;++x) {
        top.px[y][x]=0xff112233;bottom.px[y][x]=0xff000000u|(y<<8)|x;
    }
    for(auto dims:{ScreenRect{0,0,1280,720},ScreenRect{0,0,3840,2160},ScreenRect{0,0,3440,1474},ScreenRect{0,0,777,999}})
        for(unsigned mode=0;mode<minigame_layout_count;++mode) {
            const auto layout=static_cast<MinigameLayout>(mode);
            const auto r=screen_layout(layout,dims.width,dims.height);
            for(const auto &p:{r.top,r.bottom}) {
                CHECK(p.width>0 && p.height>0 && p.x>=0 && p.y>=0 && p.x+p.width<=dims.width && p.y+p.height<=dims.height);
                CHECK(std::abs(p.width*3-p.height*4)<=3);
            }
            if(layout==MinigameLayout::TopBottom || layout==MinigameLayout::TopBottomEven)
                CHECK(r.top.y+r.top.height<=r.bottom.y);
            else if(layout==MinigameLayout::LeftRight)
                CHECK(r.top.x+r.top.width<=r.bottom.x);
            else
                CHECK(r.bottom.x+r.bottom.width<=r.top.x);
            if(layout==MinigameLayout::TopBottomEven)
                CHECK(std::abs(r.top.height-r.bottom.height)<=1);
            uint16_t x=0,y=0;
            CHECK(!screen_touch(r.bottom,r.top.x+r.top.width/2,r.top.y+r.top.height/2,x,y));
            CHECK(!screen_touch(r.bottom,r.bottom.x-1,r.bottom.y,x,y));
            CHECK(!screen_touch(r.bottom,r.bottom.x+r.bottom.width,r.bottom.y,x,y));
            CHECK(!screen_touch(r.bottom,r.bottom.x,r.bottom.y+r.bottom.height,x,y));
            CHECK(screen_touch(r.bottom,r.bottom.x,r.bottom.y,x,y) && x==0 && y==0);
            CHECK(screen_touch(r.bottom,r.bottom.x+r.bottom.width/2,r.bottom.y+r.bottom.height/2,x,y) && std::abs(int(x)-128)<=1 && std::abs(int(y)-96)<=1);
            std::vector<uint32_t> pixels;
            screen_compose(top,bottom,r,dims.width,dims.height,pixels);
            CHECK(pixels.size()==size_t(dims.width)*dims.height);
            CHECK(pixels[size_t(r.top.y+r.top.height/2)*dims.width+r.top.x+r.top.width/2]==0xff112233);
            CHECK(pixels[size_t(r.bottom.y+r.bottom.height/2)*dims.width+r.bottom.x+r.bottom.width/2]==(0xff000000u|(y<<8)|x));
        }
    video_set_minigame_active(true);
    CHECK(video_dual_screen_active() && !video_minimap_visible());
    video_set_pause_screen(true);CHECK(!video_dual_screen_active());
    video_set_pause_screen(false);CHECK(video_dual_screen_active());
    video_set_minigame_active(false);CHECK(!video_dual_screen_active());
    const auto credits=credits_layout(1280,720);
    CHECK(credits.top.x==0 && credits.bottom.x==640);
    CHECK(credits.top.width==640 && credits.bottom.width==640);
    CHECK(credits.top.height==480 && credits.bottom.height==480);
    video_set_minimap_gameplay(true);
    video_set_credits_active(true);
    CHECK(video_dual_screen_active() && !video_minimap_visible());
    video_set_credits_active(false);
    CHECK(!video_dual_screen_active());
    video_set_game_over_active(true);
    CHECK(video_dual_screen_active() && !video_minimap_visible());
    video_set_pause_screen(true);CHECK(!video_dual_screen_active());
    video_set_pause_screen(false);CHECK(video_dual_screen_active());
    video_set_game_over_active(false);
    CHECK(!video_dual_screen_active());
    video_set_minimap_gameplay(false);
    CHECK(screen_dual_capture_active(0x80330010,0x8084,0x0405,true));
    CHECK(screen_dual_capture_active(0x80360010,0x8480,0x1005,false));
    CHECK(!screen_dual_capture_active(0x00330010,0x8084,0x0405,true));
    CHECK(!screen_dual_capture_active(0x80330010,0x8080,0x0405,true));
    CHECK(!screen_dual_capture_active(0x80360010,0x8480,0x0005,false));
    CHECK(!screen_dual_capture_active(0x80360010,0x8480,0x1005,true));
    for(unsigned mode=0;mode<minigame_layout_count;++mode) {
        VideoSettings s;s.minigame_layout=static_cast<MinigameLayout>(mode);video_set_settings(s);
        CHECK(video_save_settings("screen-layout-smoke.ini"));
        video_set_settings(VideoSettings{});CHECK(video_load_settings("screen-layout-smoke.ini"));
        CHECK(video_get_settings().minigame_layout==static_cast<MinigameLayout>(mode));
    }
    for(const char *invalid:{"minigame_layout=4\n","minigame_layout=256\n","minigame_layout=-1\n"}) {
        FILE *f=std::fopen("screen-layout-smoke.ini","wb");CHECK(f);if(!f)return 1;
        std::fputs(invalid,f);std::fclose(f);CHECK(video_load_settings("screen-layout-smoke.ini"));
        CHECK(video_get_settings().minigame_layout==MinigameLayout::TopBottom);
    }
    // Mission selection occupies one canvas; its inset maps back to the
    // original touch controls, including resized/letterboxed windows.
    for(auto dims:{ScreenRect{0,0,256,192},ScreenRect{0,0,1280,720},ScreenRect{0,0,3840,2160},ScreenRect{0,0,777,999}}){
        const auto s=star_select_layout(dims.width,dims.height);
        CHECK(s.bottom.width==0 && s.bottom.height==0);
        CHECK(s.top.width>0 && s.top.height>0 && std::abs(s.top.width*3-s.top.height*4)<=3);
        uint16_t tx=0,ty=0;
        CHECK(star_select_touch(s.top,s.top.x+s.top.width*128/256,s.top.y+s.top.height*124/192,tx,ty));
        CHECK(std::abs(int(tx)-128)<=4 && std::abs(int(ty)-96)<=4);
        CHECK(!star_select_touch(s.top,s.top.x+s.top.width/2,s.top.y+s.top.height*50/192,tx,ty));
        CHECK(!star_select_touch(s.top,s.top.x+s.top.width/2,
            s.top.y+(s.top.height*160+191)/192,tx,ty));
        CHECK(!star_select_touch(s.top,s.top.x-1,s.top.y,tx,ty));
    }
    for(auto &row:bottom.px)for(auto &pixel:row)pixel=0xffffffffu;
    for(auto &row:top.px)for(auto &pixel:row)pixel=0xff112233u;
    bottom.px[96][128]=0xffff00ffu;
    bottom.px[189][128]=0xffcc2211u;
    star_select_overlay(bottom,top);
    CHECK(top.px[124][128]==0xffff00ffu); // retained character pixel
    CHECK(top.px[129][128]==0xffffffffu); // decorative medal removed
    CHECK(top.px[155][128]==0xffffffffu); // medal rim beneath the prompt removed
    CHECK(top.px[159][128]==0xffcc2211u); // final inset row
    CHECK(top.px[160][128]==0xff112233u); // course title retained, even under the inset
    CHECK(top.px[32][128]==0xff112233u);  // native Star geometry retained
    std::remove("screen-layout-smoke.ini");
    std::puts("Screen layout: geometry, touch bounds, composition, scene state, settings persistence checked");
    return failures?1:0;
}
