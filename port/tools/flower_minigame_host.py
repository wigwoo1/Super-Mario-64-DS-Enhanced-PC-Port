"""Construct the recovered Flower scene with the host compiler's vtable."""
import re


def relocate_callbacks(text):
    """Replace the Flower helper's four ARM callback descriptors on the host."""
    if 'void func_ov006_020c3adc(char *p)' not in text:
        return text
    records = (
        ('*(struct S *)(p + 0x0) = data_ov006_0213aec0;', 'p', '020c3ad8'),
        ('*(S8 *)c = *(S8 *)&data_ov006_0213aec8[0];', 'c', '020c395c'),
        ('*(struct S *)(p + 0x0) = data_ov006_0213aed0;', 'p', '020c38ac'),
        ('*(struct S *)(p + 0x0) = data_ov006_0213aed8;', 'p', '020c3904'),
    )
    for old, receiver, address in records:
        if text.count(old) != 1:
            raise ValueError('Flower callback descriptor changed: ' + address)
        text = text.replace(old, f'((int *){receiver})[0] = (int)&func_ov006_{address}; '
                                 f'((int *){receiver})[1] = 0;')
    # The shared 3D helper submits the model before the scene's sprites.
    # Capture pending versus displayed geometry to locate scanout failures.
    anchor = '    ((Obj*)(c + 0xd18))->f5(0);'
    if text.count(anchor) != 1:
        raise ValueError('Flower 3D model submission changed')
    text = text.replace(anchor, '''
    size_t pc_flower_before = 0;
    if (std::getenv("SM64DS_PC_FLOWER_RENDER_TRACE"))
        ntr::gx_polygons(pc_flower_before);
''' + anchor + '''
    if (std::getenv("SM64DS_PC_FLOWER_RENDER_TRACE")) {
        static unsigned calls=0;
        if (++calls % 120 == 1) {
            if(calls==121) if(const char *path=std::getenv("SM64DS_PC_FLOWER_SUBMIT_DUMP")) {
                ntr::Framebuffer layer{};
                for(auto &row:layer.px) for(auto &pixel:row) pixel=0xff000000u;
                ntr::gx_render_pending(layer);
                ntr::ppu_write_bmp(path,layer);
            }
            size_t pending=0, displayed=0;
            const auto *p = ntr::gx_polygons(pending);
            const auto *d = ntr::gx_display_polygons(displayed);
            const auto *model = reinterpret_cast<const unsigned char *>(c+0xd18);
            unsigned in_front=0, on_screen=0;
            for (size_t i=0; i<pending; ++i) for (const auto &v:p[i].v) {
                if (v.w>0) ++in_front;
                if (v.w>0 && v.x>=0 && v.x<256 && v.y>=0 && v.y<192 && v.z>=0 && v.z<=1) ++on_screen;
            }
            const auto *file = *reinterpret_cast<const unsigned char *const *>(model+8);
            const auto slot = reinterpret_cast<uintptr_t>((*reinterpret_cast<void ***>(c+0xd18))[5]);
            const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));
            std::fprintf(stderr,"[native Flower model] file=%p magic=%02x%02x%02x%02x slot5_rva=%08x front=%u onscreen=%u\\n",
                file,file?file[0]:0,file?file[1]:0,file?file[2]:0,file?file[3]:0,
                unsigned(slot-base),in_front,on_screen);
            auto bounds = [](const ntr::GxTriangle *tris, size_t count) {
                float min_x=1e30f, max_x=-1e30f, min_y=1e30f, max_y=-1e30f;
                for (size_t i=0; i<count; ++i) for (const auto &v:tris[i].v) {
                    if (v.x<min_x) min_x=v.x; if (v.x>max_x) max_x=v.x;
                    if (v.y<min_y) min_y=v.y; if (v.y>max_y) max_y=v.y;
                }
                std::fprintf(stderr," [%g,%g;%g,%g]",min_x,max_x,min_y,max_y);
            };
            std::fprintf(stderr,"[native Flower GX] before=%zu pending=%zu displayed=%zu vptr=%p base_file=%p components_file=%p\\n",
                pc_flower_before,pending,displayed,*reinterpret_cast<void **>(c+0xd18),
                *reinterpret_cast<void **>(c+0xd1c),*reinterpret_cast<void **>(c+0xd20));
            std::fprintf(stderr,"[native Flower bounds] pending"); bounds(p,pending);
            std::fprintf(stderr," displayed"); bounds(d,displayed);
            std::fprintf(stderr,"\\n");
        }
    }
''')
    return ('#include "ntr/gx.h"\n#include <cstdio>\n#include <cstdlib>\n#include <cstdint>\n#include <windows.h>\n'
            'extern "C" void func_ov006_020c3ad8(void);\n'
            'extern "C" void func_ov006_020c395c(int *);\n'
            'extern "C" void func_ov006_020c38ac(void);\n'
            'extern "C" void func_ov006_020c3904(void);\n' + text)


def trace_render(text):
    # Opt-in diagnostics distinguish a missing render callback from a GPU
    # composition problem without changing the scene's normal behavior.
    render = 's32 dScMgFlower_c::Render()\n{'
    if text.count(render) != 1:
        raise ValueError('Flower render callback changed')
    text = text.replace(render, render + '''
    if (std::getenv("SM64DS_PC_FLOWER_RENDER_TRACE")) {
        static unsigned calls = 0;
        if (++calls % 120 == 1)
            std::fprintf(stderr, "[native Flower render] call=%u scene=%p\\n",
                         calls, static_cast<void *>(this));
    }
''')
    face = '    func_ov004_020afdd0(data_ov006_0213ab94[mFaceSprite], 0x80, 0x60, -1, 1);'
    if text.count(face) != 1:
        raise ValueError('Flower face sprite call changed')
    text = text.replace(face, '''
    const int pc_main_before=data_0209e664, pc_sub_before=data_0209e670;
''' + face + '''
    if (std::getenv("SM64DS_PC_FLOWER_RENDER_TRACE")) {
        static unsigned face_calls=0;
        if (++face_calls % 120 == 1)
            std::fprintf(stderr,"[native Flower face] owner=%p scene=%p sprite=%u main=%d->%d sub=%d->%d\\n",
                data_ov004_020beb68,this,unsigned(mFaceSprite),pc_main_before,data_0209e664,
                pc_sub_before,data_0209e670);
    }
''')
    submit = '    func_ov006_020c3bf4(self + 0x51f8);'
    if text.count(submit) != 1:
        raise ValueError('Flower model submission changed')
    text = text.replace(submit, submit + '''
    if (std::getenv("SM64DS_PC_FLOWER_RENDER_TRACE")) {
        static unsigned matrix_calls = 0;
        if (++matrix_calls % 120 == 1) {
            const int *camera = reinterpret_cast<const int *>(self + 0x4660);
            const int *matrix = reinterpret_cast<const int *>(self + 0x5f2c);
            extern int data_0209b3ec[12];
            unsigned mismatch=0;
            for (unsigned i=0;i<12;++i) mismatch += camera[i] != data_0209b3ec[i];
            {
                std::fprintf(stderr, "[native Flower matrices] global_mismatch=%u eye=%d,%d,%d target=%d,%d,%d view_t=%d,%d,%d model_t=%d,%d,%d\\n",
                    mismatch,
                    camera[0xa0/4],camera[0xa4/4],camera[0xa8/4],
                    camera[0xac/4],camera[0xb0/4],camera[0xb4/4],
                    camera[9],camera[10],camera[11],matrix[9],matrix[10],matrix[11]);
            }
        }
    }
''')
    return ('#include <cstdio>\n#include <cstdlib>\nextern "C" int data_0209b3ec[12];\n'
            'extern "C" int data_0209e664, data_0209e670;\n'
            'extern "C" void *data_ov004_020beb68;\n' + text)


def transform(text):
    pattern = r'extern "C" void\* dScMgFlower_c_classInit\(void\)\{[\s\S]*?\n\}'
    replacement = '''extern "C" void* dScMgFlower_c_classInit(void) {
    void *storage = _ZN7fBase_cnwEj(0x5ff8);
    if (!storage) return nullptr;
    auto *scene = ::new (storage) dScMgFlower_c;
    auto *bytes = static_cast<char *>(storage);
    __cxa_vec_ctor(bytes + 0x4f38, 0x16, 0x20,
                   (void*)func_ov006_0212b88c, (void*)func_ov006_0212a650);
    func_ov006_020c3f54(bytes + 0x51f8);
    return scene;
}'''
    text, count = re.subn(pattern, replacement, text)
    if count != 1:
        raise ValueError('Flower scene factory changed')
    return '#include <new>\n#include "dScMgFlower_c.h"\n' + text
