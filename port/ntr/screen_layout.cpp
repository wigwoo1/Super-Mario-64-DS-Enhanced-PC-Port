#include "ntr/screen_layout.h"
#include <algorithm>

namespace ntr {
bool screen_dual_capture_active(uint32_t capture_control, uint16_t banks_cd,
                                uint32_t sub_display_control, bool engine_a_on_top) {
    // These routes capture the entire engine A image. The blend coefficients
    // are irrelevant because source B is not selected.
    const uint32_t capture_route=capture_control&0xe3ff0000u;
    if(engine_a_on_top)
        return capture_route==0x80330000u && banks_cd==0x8084u &&
               (sub_display_control&0x0400u)!=0;
    return capture_route==0x80360000u && banks_cd==0x8480u &&
           (sub_display_control&0x1000u)!=0;
}
namespace {
constexpr int course_caption_top=160;
constexpr ScreenRect star_controls{80,88,96,72};
static_assert(star_controls.y+star_controls.height<=course_caption_top);
}
DualScreenLayout star_select_layout(unsigned width,unsigned height) {
    return {screen_fit(4,3,{0,0,int(width),int(height)}),{}};
}
bool star_select_touch(const ScreenRect &canvas,int x,int y,uint16_t &ds_x,uint16_t &ds_y) {
    uint16_t cx=0,cy=0;
    if(!screen_touch(canvas,x,y,cx,cy)){ds_x=ds_y=0;return false;}
    return screen_touch(star_controls,cx,cy,ds_x,ds_y);
}
void star_select_overlay(const Framebuffer &controls,Framebuffer &canvas) {
    // Cover only the decorative course medal/number; keep score, mission,
    // course name and corner counters in their original upper-screen places.
    const auto backdrop=controls.px[0][0]|0xff000000u;
    for(int y=94;y<course_caption_top;++y)for(int x=64;x<192;++x)canvas.px[y][x]=backdrop;
    for(int y=0;y<star_controls.height;++y)for(int x=0;x<star_controls.width;++x){
        const auto pixel=controls.px[y*SCREEN_H/star_controls.height][x*SCREEN_W/star_controls.width];
        // The original lower-screen backdrop is white. Keying it preserves
        // the course name beneath the inset without introducing a panel seam.
        if(!(pixel>>24)||(pixel&0xffffffu)==(backdrop&0xffffffu))continue;
        canvas.px[star_controls.y+y][star_controls.x+x]=pixel;
    }
}
ScreenRect screen_fit(unsigned source_width,unsigned source_height,const ScreenRect &slot) {
    if(slot.width<=0 || slot.height<=0 || !source_width || !source_height) return {};
    int w=slot.width,h=int(int64_t(w)*source_height/source_width);
    if(h>slot.height) { h=slot.height;w=int(int64_t(h)*source_width/source_height); }
    return {slot.x+(slot.width-w)/2,slot.y+(slot.height-h)/2,w,h};
}
namespace {
ScreenRect fit(int x,int y,int width,int height) { return screen_fit(4,3,{x,y,width,height}); }
}
DualScreenLayout credits_layout(unsigned width, unsigned height) {
    const int w=static_cast<int>(width), h=static_cast<int>(height);
    const int split=w/2;
    return {fit(0,0,split,h),fit(split,0,w-split,h)};
}
DualScreenLayout screen_layout(MinigameLayout mode, unsigned width, unsigned height) {
    const int w=static_cast<int>(width),h=static_cast<int>(height);
    if(mode==MinigameLayout::LeftRight) {
        const int split=w*3/4;
        return {fit(0,0,split,h),fit(split,0,w-split,h)};
    }
    if(mode==MinigameLayout::RightLeft) {
        const int split=w-w*3/4;
        return {fit(split,0,w-split,h),fit(0,0,split,h)};
    }
    const int split=mode==MinigameLayout::TopBottomEven?h/2:h*3/4;
    return {fit(0,0,w,split),fit(0,split,w,h-split)};
}
MinigameLayout screen_layout_step(MinigameLayout mode, int direction) {
    const auto offset=direction>0?1:minigame_layout_count-1;
    return static_cast<MinigameLayout>((static_cast<unsigned>(mode)+offset)%minigame_layout_count);
}
const char *screen_layout_name(MinigameLayout mode) {
    switch(mode) {
    case MinigameLayout::LeftRight:return "LEFT/RIGHT";
    case MinigameLayout::RightLeft:return "RIGHT/LEFT";
    case MinigameLayout::TopBottomEven:return "TOP/BOTTOM 50/50";
    default:return "TOP/BOTTOM 75/25";
    }
}
bool screen_touch(const ScreenRect &r,int x,int y,uint16_t &ds_x,uint16_t &ds_y) {
    ds_x=ds_y=0;
    if(r.width<=0 || r.height<=0 || x<r.x || y<r.y || x>=r.x+r.width || y>=r.y+r.height) return false;
    ds_x=static_cast<uint16_t>((x-r.x)*SCREEN_W/r.width);
    ds_y=static_cast<uint16_t>((y-r.y)*SCREEN_H/r.height);
    return true;
}
void screen_compose(const Framebuffer &top,const Framebuffer &bottom,
                    const DualScreenLayout &layout,unsigned width,unsigned height,
                    std::vector<uint32_t> &output) {
    output.assign(static_cast<size_t>(width)*height,0xff000000u);
    auto draw=[&](const Framebuffer &source,const ScreenRect &r) {
        for(int y=std::max(0,r.y);y<std::min<int>(height,r.y+r.height);++y)
            for(int x=std::max(0,r.x);x<std::min<int>(width,r.x+r.width);++x)
                output[static_cast<size_t>(y)*width+x]=source.px[(y-r.y)*SCREEN_H/r.height][(x-r.x)*SCREEN_W/r.width]|0xff000000u;
    };
    draw(top,layout.top);draw(bottom,layout.bottom);
}
}
