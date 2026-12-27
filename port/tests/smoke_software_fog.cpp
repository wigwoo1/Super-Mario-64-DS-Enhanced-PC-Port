#include "ntr/gx.h"
#include "ntr/mmio.h"
#include <cstdio>
namespace {
void vertex(int x,int y) {
    ntr::gx_write_port(0x0400048c,uint16_t(x)|(uint32_t(uint16_t(y))<<16));
    ntr::gx_write_port(0x0400048c,0);
}
uint32_t render(bool master,bool polygon,bool w_buffer=false,bool gradient=false) {
    ntr::gx_reset();
    ntr::io_write(0x04000060,master?0x0380:0,2);
    ntr::io_write(0x04000358,0x7c00,4); // blue
    ntr::io_write(0x0400035c,0,2);
    for(unsigned i=0;i<32;++i)ntr::io_write(0x04000360+i,gradient && i==0?0:127,1);
    if(w_buffer)ntr::gx_write_port(0x04000540,2);
    ntr::gx_write_port(0x040004a4,0x001f00c0u|(polygon?0x8000u:0u));
    ntr::gx_write_port(0x04000480,31); // red
    ntr::gx_write_port(0x04000500,0);
    vertex(-2048,-2048);vertex(2048,-2048);vertex(0,2048);
    ntr::gx_write_port(0x04000504,0);
    if(w_buffer)ntr::gx_write_port(0x04000540,0);
    ntr::Framebuffer fb;
    for(auto &row:fb.px)for(auto &p:row)p=0xff101820;
    ntr::gx_render(fb);
    return fb.px[96][128];
}
uint32_t render_clear(bool clear_fog, unsigned clear_alpha) {
    ntr::gx_reset();
    ntr::io_write(0x04000060,0x0380,2);
    ntr::io_write(0x04000350,(clear_alpha<<16)|31u|(clear_fog?0x8000u:0u),4);
    ntr::io_write(0x04000354,0x7fff,2);
    ntr::io_write(0x04000358,0x7c00,4);
    ntr::io_write(0x0400035c,0,2);
    for(unsigned i=0;i<32;++i)ntr::io_write(0x04000360+i,127,1);
    // Scanout supplies the opaque rear plane before the geometry pass.
    // With a translucent clear, the underlying 2D pixel must stay untouched.
    ntr::Framebuffer fb;
    for(auto &row:fb.px)for(auto &p:row)p=clear_alpha==31?0xffff0000:0xff101820;
    ntr::gx_render(fb);
    return fb.px[96][128];
}
}
int main() {
    if(!ntr::io_init())return 2;
    const uint32_t red=0xffff0000,blue=0xff0000ff;
    const uint32_t actual[]={render(false,true),render(true,false),render(true,true),render(true,true,true)};
    const uint32_t expected[]={red,red,blue,blue};
    for(unsigned i=0;i<4;++i) if(actual[i]!=expected[i]) {
        std::fprintf(stderr,"fog case %u got %08x expected %08x\n",i,actual[i],expected[i]);
        return 1;
    }
    // At identity projection W=1 gives depth 8, while Z=0 gives depth
    // approximately 16383. With step=128, only the Z-buffered pixel is fogged.
    if(render(true,true,false,true)!=blue || render(true,true,true,true)!=red) {
        std::fputs("Z/W fog depth selection failed\n",stderr);
        return 1;
    }
    if(render_clear(true,31)!=blue || render_clear(false,31)!=red ||
       render_clear(true,0)!=0xff101820) {
        std::fputs("Opaque rear-plane fog or transparent clear failed\n",stderr);
        return 1;
    }
    return 0;
}
