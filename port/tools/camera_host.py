"""Recover the camera's startup records and preserve their native layout."""
import re
import struct

MODE_START, MODE_END = 0x02086fcc, 0x0208751c


def bindings(root):
    initializer = (root / 'src/unnamed/arm9/0207/__sinit_02073a24.c').read_text()
    symbols = (root / 'config/arm9/symbols.txt').read_text()
    methods = {int(address, 16): name for name, address in re.findall(
        r'^(\S+) kind:function\([^\n]*?addr:0x([\da-fA-F]+)', symbols, re.M)}
    arm = (root / 'extracted/arm9_dec.bin').read_bytes()
    pairs = {}
    for record, slot, constant in re.findall(
            r'(data_[\da-f]+)\.p([01]) = (data_[\da-f]+);', initializer):
        target, adjustment = struct.unpack_from('<II', arm, int(constant[5:], 16) - 0x02004000)
        if adjustment != 0 or target not in methods:
            raise ValueError(f'Unsupported camera descriptor {constant}')
        pairs.setdefault(record, {})[int(slot)] = methods[target]
    if len(pairs) != 19 or any(set(slots) != {0, 1} for slots in pairs.values()):
        raise ValueError('Camera startup record roster changed')
    return pairs


def owned_names(root):
    symbols = (root / 'config/arm9/symbols.txt').read_text()
    modes = {name: int(address, 16) for name, address in re.findall(
        r'^(data_[\da-f]+) kind:data\([^\n]*?addr:0x([\da-fA-F]+)', symbols, re.M)
        if MODE_START <= int(address, 16) < MODE_END}
    return bindings(root), modes


def write_sources(root, directory):
    pairs, modes = owned_names(root)
    # Three recovered workers have void return types. Their original callers
    # ignore the result, but typed wrappers avoid calling them as int functions.
    void_workers = {'func_0200987c', 'func_020094c0', 'func_02005000'}
    cpp = ['#include <cstddef>', '#include "dCamera_c.h"', 'extern "C" {']
    for name in sorted(void_workers):
        cpp += [f'void {name}(void *);',
                f'int pc_camera_{name}(void *self) {{ {name}(self); return 1; }}']
    cpp += [f'extern unsigned char {name}[];' for name in pairs]
    cpp += ['int pc_camera_state_id(const void *object) {',
            '    if (!object) return -1;',
            '    const auto *camera = static_cast<const dCamera_c *>(object);']
    for name in pairs:
        cpp.append(f'    if ((const void *)camera->mState == {name}) return 0x{name[5:]}u;')
    cpp += ['    return -2;', '}', '}',
            'static_assert(sizeof(dCamera_c) == 0x1a8, "native camera layout");',
            'static_assert(offsetof(dCamera_c, mState) == 0x138, "native camera state");',
            'static_assert(offsetof(dCamera_c, mFlags) == 0x154, "native camera flags");']
    asm = ['; Generated from local camera startup descriptors and mode bytes.',
           '.386', '.model flat', '.data', 'ALIGN 4']
    targets = {name for slots in pairs.values() for name in slots.values()}
    for name in sorted(targets):
        target = 'pc_camera_' + name if name in void_workers else name
        asm.append(f'EXTERN _{target}:PROC')
    for record, slots in pairs.items():
        asm += [f'PUBLIC _{record}', f'_{record} LABEL BYTE']
        for slot in range(2):
            name = slots[slot]
            target = 'pc_camera_' + name if name in void_workers else name
            asm += [f'DWORD OFFSET _{target}', 'DWORD 0']
    # Several state initializers index this table by index*0x28, and the
    # workers compare mode addresses. Interior labels must share one allocation.
    arm = (root / 'extracted/arm9_dec.bin').read_bytes()
    asm.append('ALIGN 4')
    for address in range(MODE_START, MODE_END, 4):
        for name, label in modes.items():
            if label == address:
                asm += [f'PUBLIC _{name}', f'_{name} LABEL BYTE']
        value = struct.unpack_from('<I', arm, address - 0x02004000)[0]
        asm.append(f'DWORD 0{value:08x}h')
    asm.append('END')
    directory.mkdir(parents=True, exist_ok=True)
    outputs = []
    for name, lines in (('camera_native_data.cpp', cpp), ('camera_native_data.asm', asm)):
        output = directory / name
        text = '\n'.join(lines) + '\n'
        if not output.exists() or output.read_text() != text:
            output.write_text(text)
        outputs.append(output.as_posix())
    return outputs


def transform(text):
    render='int dCamera_c::Render()\n{'
    assert text.count(render)==1,'camera render changed'
    text=text.replace(render,render+'\n    ntr::video_set_cannon_sight(false);',1)
    sight='_ZN3OAM6RenderEbP7OamAttriiii5Fix12IiES3_ii(0, (OamAttr *)&data_ov002_0210c3b0, 0x80, 0x60, -1, -1, 0x1000, 0x1000, 0, -1);'
    assert text.count(sight)==1,'original cannon sight submission changed'
    text=text.replace(sight,'ntr::video_set_cannon_sight(true);',1)
    old = 'typedef int (CamPmfHost::*CamPmf)();'
    new = ('struct CamPmf { int (__cdecl *function)(void *); int adjustment; };\n'
           'static_assert(sizeof(CamPmf) == 8, "camera callback stride");')
    if old not in text:
        raise ValueError('Camera dispatcher declaration changed')
    text = text.replace(old, new)
    for old, new in (
            ('return (c->**p)();', 'return p->function(c_);'),
            ('r5 = (ch->**pp)();', 'r5 = pp->function(self);')):
        if text.count(old) != 1:
            raise ValueError('Camera dispatcher body changed')
        text = text.replace(old, new)
    anchor = '    void *lookdir = &data_02086efc;'
    if text.count(anchor) != 1:
        raise ValueError('Camera render eye conversion changed')
    # Scale the temporary render eye, before the original /8 conversion. The
    # tracking camera and saved dialogue/cutscene coordinates remain untouched.
    anchor = '    {\n        s32 s2 = (s32)(sp[2] + 4) >> 3;'
    if text.count(anchor) != 1:
        raise ValueError('Camera render coordinate conversion changed')
    text = text.replace(anchor, '    pc_camera_zoom(this, sp);\n'
                        '    pc_fortress_wall_star_view(this, sp);\n'
                        '    if (data_0209f2f8 == 38 && pc_camera_gameplay(this))\n'
                        '        pc_camera_clear_firesea_floor(sp);\n\n' + anchor)
    behavior = '// @symbol _ZN9dCamera_c8BehaviorEv'
    step = '            func_0200ca50(c);'
    if text.count(behavior) != 1 or text.count(step) != 1:
        raise ValueError('Camera behavior dispatch changed')
    text = text.replace(behavior, 'static void pc_camera_preset_step(dCamera_c *);\n\n' + behavior)
    text = text.replace(step, '            pc_camera_preset_step(this);')
    text = text.replace('// @symbol _ZN9dCamera_c6RenderEv',
                        'static bool pc_camera_gameplay(const dCamera_c *);\n'
                        'static void pc_camera_zoom(dCamera_c *, s32 *);\n'
                        'static void pc_fortress_wall_star_view(const dCamera_c *, s32 *);\n'
                        'extern "C" void pc_camera_clear_firesea_floor(s32 *);\n\n'
                        '// @symbol _ZN9dCamera_c6RenderEv')
    # The original lens eases from its authored angle to a narrower idle lens.
    # Keeping the eye distance steady alone cannot remove that visible zoom.
    # Use the authored lens while the player controls the ordinary camera;
    # scripted and inspection cameras keep the original blend.
    lens = 's32 t = *(s32 *)((char *)self + 0x168);'
    if text.count(lens) != 1:
        raise ValueError('Camera movement lens blend changed')
    text = text.replace(lens,
        's32 t = pc_camera_gameplay(self) ? 0x1000 : *(s32 *)((char *)self + 0x168);')
    presentation = '    dView_c::Render();'
    if text.count(presentation) != 1:
        raise ValueError('Camera presentation hook changed')
    text = text.replace(presentation, '''    if(pc_camera_gameplay(self)) {
        const auto *player=reinterpret_cast<const unsigned char *>(self->mTargetPlayer);
        ntr::gx_motion_camera(reinterpret_cast<const s32 *>(reinterpret_cast<const char *>(self)+0x50),
                              sp+3,reinterpret_cast<uintptr_t>(self),
                              (static_cast<unsigned>(data_0209f2f8)<<8)|player[0xcc]);
    } else ntr::gx_motion_camera(nullptr,nullptr,0,0);
''' + presentation,1)
    text = ('#include "ntr/video.h"\n#include "ntr/input.h"\n#include "ntr/rt.h"\n#include "ntr/gx.h"\n#include "ntr/camera_controls.h"\n'
            '#include "ntr/camera_idle_radius.h"\n#include "dBgPi.h"\n'
            '#include <algorithm>\n#include <cmath>\n#include <climits>\n' + text)
    text += r'''
extern "C" int pc_chomp_release_target(int *);
extern "C" bool pc_camera_on_vertical_lift(const void *);
extern "C" unsigned pc_fortress_wall_star_focus(const void *, s32 *);
extern "C" bool pc_player_is_squished(const void *);
extern "C" void pc_camera_set_movement_yaw_offset(short, int);
extern "C" void func_02035428(char *);
// Existing host C-ABI veneers in hal/cxxname_bridge.cpp. Keep the full native
// Actr/Lin declarations out of this camera shard's opaque collision records.
extern "C" int _ZNK10dBgCh_Actr10IsOnGroundEv(const void *);
extern "C" void *_ZNK10dBgCh_Actr14GetFloorResultEv(const void *);
extern "C" u16 data_0209f49c[], data_0209f49e[];
extern "C" u8 gActivePlayerSlot;

static bool pc_camera_gameplay(const dCamera_c *camera)
{
    const auto *player=reinterpret_cast<const unsigned char *>(camera->mTargetPlayer);
    return player && *reinterpret_cast<const u16 *>(player+0xc)==0xbf &&
        !player[0x6f6] && !player[0x709] &&
        !data_0209fc48 && !data_0209f294 && !data_0209f20c && !data_0209f2c4 &&
        camera->mState!=reinterpret_cast<const dCamera_c::State *>(&data_0209b098);
}

static void pc_fortress_wall_star_view(const dCamera_c *camera,s32 *view)
{
    static unsigned previous_star=0;
    static double clear_yaw=0;
    static bool using_alternate_eye=false;
    s32 focus[3];
    const auto star=pc_fortress_wall_star_focus(
        reinterpret_cast<const void *>(camera->mTargetPlayer),focus);
    const bool new_star=star!=previous_star;
    if(new_star) {
        previous_star=star;
        using_alternate_eye=false;
    }
    if(!star || ntr::video_pause_screen())return;

    const Vec3 target={focus[0],focus[1],focus[2]};
    const Vec3 original={view[3],view[4],view[5]};
    const auto blocked=[](const Vec3 &a,const Vec3 &b) {
        dBgCh_Lin ray;
        _ZN9dBgCh_LinC1Ev(&ray);
        _ZN9dBgCh_Lin13SetObjAndLineERK7Vector3S2_P8dActor_c(&ray,&a,&b,nullptr);
        const bool hit=_ZN9dBgCh_Lin10DetectClsnEv(&ray)!=0;
        _ZN9dBgCh_LinD1Ev(&ray);
        return hit;
    };
    const double original_yaw=std::atan2(double(original.z)-target.z,double(original.x)-target.x);
    if(new_star)clear_yaw=original_yaw;
    if(!using_alternate_eye && !blocked(target,original) && !blocked(original,target)) {
        clear_yaw=original_yaw;
        return;
    }

    // The scripted orbit can move to the other side of the ramp after the
    // airborne pickup. Hold a clear angle around the player for the remaining
    // pose to avoid switching sides whenever the original eye clears an edge.
    const double reference_yaw=clear_yaw;
    constexpr double eighth_turn=0.7853981633974483;
    constexpr int offsets[]={0,-1,1,-2,2,-3,3,4};
    for(int offset:offsets) {
        const double yaw=reference_yaw+offset*eighth_turn;
        const Vec3 eye={target.x+int(600*4096*std::cos(yaw)),target.y+120*4096,
                        target.z+int(600*4096*std::sin(yaw))};
        if(blocked(target,eye) || blocked(eye,target))continue;
        clear_yaw=yaw;
        using_alternate_eye=true;
        view[0]=target.x;view[1]=target.y;view[2]=target.z;
        view[3]=eye.x;view[4]=eye.y;view[5]=eye.z;
        if(std::getenv("SM64DS_PC_CAMERA_ZOOM_TRACE"))
            std::fprintf(stderr,"[fortress star camera] tick=%llu star=%u look=%d,%d,%d eye=%d,%d,%d\n",
                         static_cast<unsigned long long>(ntr::rt_frame()),star,
                         target.x,target.y,target.z,eye.x,eye.y,eye.z);
        return;
    }
}

static void pc_camera_preset_step(dCamera_c *camera)
{
    static dCamera_c *previous_camera=nullptr;
    static u16 previous_turn=0;
    const u16 turn=pc_camera_gameplay(camera) && !ntr::video_pause_screen()
        ? ntr::input_state().camera_preset_turn : 0;
    const u16 edge=previous_camera==camera ? u16(turn & ~previous_turn) : turn;
    previous_camera=camera;
    previous_turn=turn;
    if(!turn || gActivePlayerSlot!=0) {
        func_0200ca50(camera);
        return;
    }

    // The camera worker reads the mapped logical controls. Scope the extra
    // turn to this call so the same bits never reach player or menu input.
    const u16 saved_held=data_0209f49c[0],saved_pressed=data_0209f49e[0];
    data_0209f49c[0]=u16((saved_held&~0x300u)|turn);
    data_0209f49e[0]=u16((saved_pressed&~0x300u)|edge);
    func_0200ca50(camera);
    data_0209f49c[0]=saved_held;
    data_0209f49e[0]=saved_pressed;
}

// Native distance zoom, using the camera's own background collision filter.
static void pc_camera_zoom(dCamera_c *camera, s32 *view)
{
    // Preserve the incoming render pose for the opt-in polygon audit only.
    const s32 audit_input_view[]={view[0],view[1],view[2],view[3],view[4],view[5]};
    static double orbit_yaw = 0.0, orbit_pitch = 0.0;
    static bool orbit_active = false, orbit_initialized = false;
    static ntr::FreeCameraResponse response;
    static ntr::PresetIdleRadius idle_radius_policy;
    static bool tightActive=false;
    static unsigned long long control_tick=~0ull;
    // Player.h pins actorID at 0xc and control-disabled/no-control bytes at
    // 0x6f6/0x709. Avoid importing its collision classes into this C shard.
    auto *player = reinterpret_cast<unsigned char *>(camera->mTargetPlayer);
    const bool is_player = player && *reinterpret_cast<const u16 *>(player+0xc) == 0xbf;
    const bool allowed = is_player &&
        !player[0x6f6] && !player[0x709] &&
        !data_0209fc48 && !data_0209f294 && !data_0209f20c && !data_0209f2c4;
    int chomp[3];
    if(is_player && (player[0x6f6] || player[0x709]) &&
       !data_0209f2c4 && pc_chomp_release_target(chomp)) {
        // Retail actor tracking keeps the eye fixed and skips its normal
        // distance/collision branch (02009e70). Keep the original look target
        // but frame the moving head outside its conservative 350-unit shadow
        // footprint. This only adjusts the temporary render eye, not gameplay.
        const double dx=double(view[3])-view[0],dy=double(view[4])-view[1],dz=double(view[5])-view[2];
        const double distance=std::sqrt(dx*dx+dy*dy+dz*dz);
        const double half_angle=*reinterpret_cast<const short *>(reinterpret_cast<const char *>(camera)+0x17a)*6.283185307179586/65536.0;
        const double minimum=350.0*4096/std::sin(half_angle>0.1?half_angle:0.1);
        if(distance>1 && distance<minimum) {
            Vec3 start={view[3],view[4],view[5]};
            Vec3 end={view[0]+static_cast<int>(dx*minimum/distance),
                      view[1]+static_cast<int>(dy*minimum/distance),
                      view[2]+static_cast<int>(dz*minimum/distance)};
            dBgCh_Lin line;
            _ZN9dBgCh_LinC1Ev(&line);
            func_0200897c(camera,&line);
            _ZN9dBgCh_Lin13SetObjAndLineERK7Vector3S2_P8dActor_c(&line,&start,&end,nullptr);
            const bool blocked=_ZN9dBgCh_Lin10DetectClsnEv(&line)!=0;
            if(blocked) {
                Vec3 hit;_ZN9dBgCh_Lin10GetClsnPosEv(&hit,&line);
                const double hx=double(hit.x)-start.x,hy=double(hit.y)-start.y,hz=double(hit.z)-start.z;
                const double length=std::sqrt(hx*hx+hy*hy+hz*hz);
                const double fraction=length>32*4096?(length-32*4096)/length:0;
                end.x=start.x+static_cast<int>(hx*fraction);
                end.y=start.y+static_cast<int>(hy*fraction);
                end.z=start.z+static_cast<int>(hz*fraction);
            }
            _ZN9dBgCh_LinD1Ev(&line);
            view[3]=end.x;view[4]=end.y;view[5]=end.z;
            if(std::getenv("SM64DS_PC_CAMERA_ZOOM_TRACE"))
                std::fprintf(stderr,"[chomp camera] tick=%llu blocked=%d base=%d,%d,%d eye=%d,%d,%d target=%d,%d,%d chomp=%d,%d,%d\n",
                    static_cast<unsigned long long>(ntr::rt_frame()),int(blocked),start.x,start.y,start.z,
                    end.x,end.y,end.z,view[0],view[1],view[2],chomp[0],chomp[1],chomp[2]);
        }
    }
    static dCamera_c *previous_camera=nullptr;
    static bool recenter_from_no_control=false;
    if(previous_camera!=camera) {previous_camera=camera;recenter_from_no_control=false;}
    const auto recenter=reinterpret_cast<dCamera_c::State *>(&data_0209b0e8);
    if(camera->mState!=recenter) recenter_from_no_control=false;
    else if(is_player && (player[0x6f6] || player[0x709])) recenter_from_no_control=true;
    if(allowed && recenter_from_no_control) {
        // GoBehindPlayer's door-exit state continually targets 128 units.
        // Keep it during no-control, then restore tracking when play resumes.
        camera->ChangeState(reinterpret_cast<dCamera_c::State *>(&data_0209b008));
        recenter_from_no_control=false;
        view[0]=camera->lookAt.x;view[1]=camera->lookAt.y;view[2]=camera->lookAt.z;
        view[3]=camera->pos.x;view[4]=camera->pos.y;view[5]=camera->pos.z;
        std::fprintf(stderr,"[camera zoom] recenter-exit tick=%llu\n",static_cast<unsigned long long>(ntr::rt_frame()));
    }
    auto settings = ntr::video_get_settings();
    static unsigned long long last_trace=0;
    if(std::getenv("SM64DS_PC_CAMERA_ZOOM_TRACE") && ntr::rt_frame()>=last_trace+30) {
        last_trace=ntr::rt_frame();
        const auto *bytes=reinterpret_cast<const unsigned char *>(camera);
        std::fprintf(stderr,"[camera native] tick=%llu state=%p mode_offset=%d flags=%x allowed=%d scale=%d,%d view=%d,%d,%d,%d,%d,%d\n",
            static_cast<unsigned long long>(ntr::rt_frame()),static_cast<void *>(camera->mState),
            camera->mState_13c-reinterpret_cast<int>(&data_02086fcc),camera->mFlags,int(allowed),
            *reinterpret_cast<const int *>(bytes+0x104),*reinterpret_cast<const int *>(bytes+0x108),
            view[0],view[1],view[2],view[3],view[4],view[5]);
        const auto controls=ntr::input_state();
        std::fprintf(stderr,"[camera controls] tick=%llu actor=%u disabled=%u no_control=%u locks=%d,%u,%u,%u fov=%d blend=%d mode=%u pad=%u right=%d,%d\n",
            static_cast<unsigned long long>(ntr::rt_frame()),player?unsigned(*reinterpret_cast<const u16 *>(player+0xc)):0,
            is_player?unsigned(player[0x6f6]):0,is_player?unsigned(player[0x709]):0,
            data_0209fc48,unsigned(data_0209f294),unsigned(data_0209f20c),unsigned(data_0209f2c4),
            int(*reinterpret_cast<const short *>(bytes+0x17a)),*reinterpret_cast<const int *>(bytes+0x168),
            unsigned(settings.camera_mode),unsigned(controls.buttons),int(controls.right_x),int(controls.right_y));
    }
    static unsigned long long handled = ~0ull;
    if (ntr::input_take_camera_zoom() && handled != ntr::rt_frame()) {
        handled = ntr::rt_frame();
        if (allowed) {
            // X's original cycle can enter St_CameraZoom (camera state b098).
            // Use its normal flag-driven exit so the player state cleans up
            // on the following tick; restore the normal camera immediately.
            if(camera->mState == reinterpret_cast<dCamera_c::State *>(&data_0209b098) || camera->mState==recenter) {
                *reinterpret_cast<u16 *>(player+0x6ce) &= ~4u;
                player[0x715]=0;
                camera->ChangeState(reinterpret_cast<dCamera_c::State *>(&data_0209b008));
                view[0]=camera->lookAt.x;view[1]=camera->lookAt.y;view[2]=camera->lookAt.z;
                view[3]=camera->pos.x;view[4]=camera->pos.y;view[5]=camera->pos.z;
                std::fprintf(stderr,"[camera zoom] inspection-exit tick=%llu\n",handled);
            }
            settings.camera_zoom = static_cast<unsigned char>((settings.camera_zoom+1)%4);
            ntr::video_set_settings(settings);
            // Original camera-mode cues: outward zoom / return to normal.
            func_02012790(settings.camera_zoom ? 7u : 6u);
            const bool saved = ntr::video_save_settings();
            std::fprintf(stderr,"[camera zoom] tick=%llu option=%u saved=%d\n",
                handled,unsigned(settings.camera_zoom),int(saved));
        }
    }
    static unsigned long long mode_handled=~0ull;
    if(ntr::input_take_camera_mode() && mode_handled!=ntr::rt_frame()) {
        mode_handled=ntr::rt_frame();
        if(allowed) {
            settings.camera_mode^=1;
            ntr::video_set_settings(settings);
            const bool saved=ntr::video_save_settings();
            // Keep the familiar camera-mode cue when switching to or from free orbit.
            func_02012790(settings.camera_mode ? 7u : 6u);
            orbit_active=false;orbit_initialized=false;
            std::fprintf(stderr,"[camera mode] tick=%llu mode=%s saved=%d\n",
                mode_handled,settings.camera_mode?"free":"preset",int(saved));
        }
    }
    int mouse_dx=0,mouse_dy=0;
    ntr::video_take_camera_mouse_motion(settings.camera_mode==1 && pc_camera_gameplay(camera),mouse_dx,mouse_dy);
    if(!allowed || settings.camera_mode!=0 || settings.camera_zoom>3)idle_radius_policy.reset();
    if (!allowed) { pc_camera_set_movement_yaw_offset(0,0); orbit_active=false; orbit_initialized=false; response.reset(); control_tick=~0ull; return; }
    const auto input = ntr::input_state();
    if(settings.camera_mode!=1) { pc_camera_set_movement_yaw_offset(0,0); orbit_active=false; orbit_initialized=false; response.reset(); control_tick=~0ull; }
    if(settings.camera_mode==0 && pc_player_is_squished(player)) {
        // The tracked point can be inside the crushing object. A ray from
        // there can shorten a clear incoming view into the moving mesh.
        tightActive=false;
        idle_radius_policy.reset();
        return;
    }
    // Free camera uses the camera object's stable tracked pose as its anchor.
    // Never derive distance from the previous render-only view: that view was
    // already orbited/zoomed and would compound every render pass.
    const Vec3 target={camera->lookAt.x,camera->lookAt.y,camera->lookAt.z};
    const Vec3 native_eye={camera->pos.x,camera->pos.y,camera->pos.z};
    const double native_dx=double(native_eye.x)-target.x;
    const double native_dy=double(native_eye.y)-target.y;
    const double native_dz=double(native_eye.z)-target.z;
    const double native_distance=std::sqrt(native_dx*native_dx+native_dy*native_dy+native_dz*native_dz);
    // Keep the farthest normal gameplay distance seen in this camera session.
    // Retail pulls the camera inward when Yoshi stops, which reads as a zoom.
    // Collision checks below can still shorten this distance when obstructed.
    static dCamera_c *distance_camera=nullptr;
    static double distance_floor=0.0;
    if(distance_camera!=camera) { distance_camera=camera; distance_floor=0.0; }
    const double max_gameplay_distance=900.0*4096.0;
    distance_floor=std::max(distance_floor,std::min(native_distance,max_gameplay_distance));
    const auto current_yaw = std::atan2(native_dz,native_dx);
    if (!orbit_initialized) {
        orbit_yaw=current_yaw;
        orbit_pitch=std::asin(std::clamp(native_dy/std::max(1.0,native_distance),-1.0,1.0));
        orbit_initialized=true;
    }
    if(settings.camera_mode==1) {
        const auto tick=ntr::rt_frame();
        const double elapsed=control_tick==~0ull || tick<control_tick?1.0/30.0:double(tick-control_tick)/60.0;
        control_tick=tick;
        const auto turn=response.update(input.right_x,input.right_y,settings,elapsed,input.camera_turn);
        const auto mouse_turn=ntr::mouse_camera_orbit(mouse_dx,mouse_dy,settings);
        orbit_yaw += turn.yaw+mouse_turn.yaw;
        orbit_pitch += turn.pitch+mouse_turn.pitch;
        orbit_pitch=std::clamp(orbit_pitch,-1.15,1.15);
        orbit_active=turn.yaw!=0 || turn.pitch!=0 || mouse_turn.yaw!=0 || mouse_turn.pitch!=0;
        if((mouse_dx || mouse_dy) && std::getenv("SM64DS_PC_CAMERA_ORBIT_TRACE"))
            std::fprintf(stderr,"[camera mouse] tick=%llu counts=%d,%d turn=%.8f,%.8f\n",
                static_cast<unsigned long long>(tick),mouse_dx,mouse_dy,mouse_turn.yaw,mouse_turn.pitch);
        if(std::getenv("SM64DS_PC_CAMERA_ORBIT_TRACE") && tick%30==0)
            std::fprintf(stderr,"[camera response] tick=%llu elapsed=%.6f turn=%.8f,%.8f sensitivity=%u invert=%u,%u acceleration=%u\n",
                static_cast<unsigned long long>(tick),elapsed,turn.yaw,turn.pitch,unsigned(settings.camera_sensitivity),
                unsigned(settings.camera_invert_x),unsigned(settings.camera_invert_y),unsigned(settings.camera_acceleration));
    }
    if(settings.camera_mode==1) {
        const int denominator[]={4,3,2,1};
        const double distance=settings.camera_zoom>0 && settings.camera_zoom<4
            ? distance_floor*4.0/denominator[settings.camera_zoom] : distance_floor;
        Vec3 start=native_eye;
        Vec3 desired={target.x+static_cast<int>(std::cos(orbit_pitch)*std::cos(orbit_yaw)*distance),
                      target.y+static_cast<int>(std::sin(orbit_pitch)*distance),
                      target.z+static_cast<int>(std::cos(orbit_pitch)*std::sin(orbit_yaw)*distance)};
        dBgCh_Lin line;
        _ZN9dBgCh_LinC1Ev(&line);func_0200897c(camera,&line);
        _ZN9dBgCh_Lin13SetObjAndLineERK7Vector3S2_P8dActor_c(&line,&start,&desired,nullptr);
        const bool blocked=_ZN9dBgCh_Lin10DetectClsnEv(&line)!=0;
        if(blocked) {
            Vec3 hit;_ZN9dBgCh_Lin10GetClsnPosEv(&hit,&line);
            const double dx=double(hit.x)-start.x,dy=double(hit.y)-start.y,dz=double(hit.z)-start.z;
            const double length=std::sqrt(dx*dx+dy*dy+dz*dz);
            const double fraction=length>32*4096?(length-32*4096)/length:0;
            desired={start.x+static_cast<int>(dx*fraction),start.y+static_cast<int>(dy*fraction),start.z+static_cast<int>(dz*fraction)};
        }
        _ZN9dBgCh_LinD1Ev(&line);
        // Collision can shift the eye off the requested orbit. Steer from
        // the rendered heading using the game's atan2(x,z) convention.
        const double rendered_x=double(desired.x)-target.x;
        const double rendered_z=double(desired.z)-target.z;
        const double heading=rendered_x!=0 || rendered_z!=0
            ? std::atan2(rendered_x,rendered_z) : 1.5707963267948966-orbit_yaw;
        const int free_camera_angle=static_cast<int>(std::lround(heading*65536.0/6.283185307179586));
        const int native_camera_angle=static_cast<int>(camera->mAngleY)+
            *reinterpret_cast<const short *>(reinterpret_cast<const char *>(camera)+0x188);
        const int movement_offset=((free_camera_angle-native_camera_angle+32768)&0xffff)-32768;
        pc_camera_set_movement_yaw_offset(static_cast<short>(movement_offset),1);
        view[0]=target.x;view[1]=target.y;view[2]=target.z;
        view[3]=desired.x;view[4]=desired.y;view[5]=desired.z;
        if(std::getenv("SM64DS_PC_CAMERA_ORBIT_TRACE")) {
            static long long last_x=0,last_z=0;static unsigned long long last=0;
            const long long dx=static_cast<long long>(view[3])-view[0],dz=static_cast<long long>(view[5])-view[2];
            if(last==0 || ntr::rt_frame()>=last+30) {
                std::fprintf(stderr,"[camera orbit] tick=%llu stick=%d,%d distance=%.2f angle=%lld,%lld changed=%d moveYaw=%d cameraAngle=%d nativeAngle=%d\n",
                    static_cast<unsigned long long>(ntr::rt_frame()),int(input.right_x),int(input.right_y),
                    std::sqrt(double(view[3]-view[0])*(view[3]-view[0])+double(view[4]-view[1])*(view[4]-view[1])+double(view[5]-view[2])*(view[5]-view[2]))/4096.0,
                    dx,dz,int(dx!=last_x || dz!=last_z),movement_offset,free_camera_angle,native_camera_angle);
                last_x=dx;last_z=dz;last=ntr::rt_frame();
            }
        }
        return;
    }
    if (settings.camera_zoom>3) return;
    const int denominator[] = {4,3,2,1};
    if(pc_camera_on_vertical_lift(player)) {
        // Authored shaft tracking can retain a large sideways look offset.
        // Recenter the temporary render pose on the supported player's torso
        // before applying the existing solid-surface camera rays below.
        const auto *position=reinterpret_cast<const s32 *>(player+0x5c);
        const s32 centered[3]={position[0],position[1]+100*4096,position[2]};
        for(int i=0;i<3;++i){view[i+3]+=centered[i]-view[i];view[i]=centered[i];}
    }
    Vec3 start = {view[3],view[4],view[5]}, end;
    const double dx=double(start.x)-view[0],dy=double(start.y)-view[1],dz=double(start.z)-view[2];
    const double current_distance=std::sqrt(dx*dx+dy*dy+dz*dz);
    // The idle-distance floor is a minimum. Preserve authored wider views
    // (such as Rainbow Ride's entrance) instead of pulling them inward.
    const double distance=std::max(distance_floor,current_distance)*4.0/denominator[settings.camera_zoom];
    if(current_distance<1 || distance<1)idle_radius_policy.reset();
    if(current_distance<1 || distance<1) return;
    end={view[0]+static_cast<int>(dx*distance/current_distance),
         view[1]+static_cast<int>(dy*distance/current_distance),
         view[2]+static_cast<int>(dz*distance/current_distance)};
    // Use the same vanish flag as the original camera's func_0200897c.
    // Keep all other solid-surface checks for these extra PC camera rays.
    auto applyVanishFilter=[&](dBgCh_Lin &ray) {
        if(player[0x6fb])func_02035428(reinterpret_cast<char *>(&ray));
    };
    bool blocked=false;
    if(distance>current_distance) {
        // Extend the engine's collision-adjusted eye only when its
        // camera-filtered ray is clear.
        dBgCh_Lin line;
        _ZN9dBgCh_LinC1Ev(&line);
        func_0200897c(camera,&line);
        _ZN9dBgCh_Lin13SetObjAndLineERK7Vector3S2_P8dActor_c(&line,&start,&end,nullptr);
        blocked=_ZN9dBgCh_Lin10DetectClsnEv(&line)!=0;
        if (blocked) {
            // Rendered detail can extend beyond simplified collision ramps.
            // A blocked extension must retain the authored temporary eye.
            end=start;
        }
        _ZN9dBgCh_LinD1Ev(&line);
    }
    {
        // Retail camera filtering can ignore solid undersides, including maze
        // shelves as well as lift landings. Keep the gameplay preset render
        // eye on the target side of the nearest original solid surface.
        Vec3 anchor={view[0],view[1],view[2]};
        dBgCh_Lin solid;
        _ZN9dBgCh_LinC1Ev(&solid);
        applyVanishFilter(solid);
        _ZN9dBgCh_Lin13SetObjAndLineERK7Vector3S2_P8dActor_c(&solid,&anchor,&end,nullptr);
        if(_ZN9dBgCh_Lin10DetectClsnEv(&solid)) {
            Vec3 hit;
            _ZN9dBgCh_Lin10GetClsnPosEv(&hit,&solid);
            const double x=double(hit.x)-anchor.x,y=double(hit.y)-anchor.y,z=double(hit.z)-anchor.z;
            const double length=std::sqrt(x*x+y*y+z*z);
            const double scale=length>32*4096 ? 1-32*4096/length : 0;
            end={anchor.x+int(x*scale),anchor.y+int(y*scale),anchor.z+int(z*scale)};
        }
        _ZN9dBgCh_LinD1Ev(&solid);
        auto lengthFrom=[](const Vec3 &a,const Vec3 &b){return std::sqrt(double(a.x-b.x)*(a.x-b.x)+double(a.y-b.y)*(a.y-b.y)+double(a.z-b.z)*(a.z-b.z));};
        auto solidEye=[&](const Vec3 &a,Vec3 b){
            dBgCh_Lin ray;_ZN9dBgCh_LinC1Ev(&ray);
            applyVanishFilter(ray);
            _ZN9dBgCh_Lin13SetObjAndLineERK7Vector3S2_P8dActor_c(&ray,&a,&b,nullptr);
            if(_ZN9dBgCh_Lin10DetectClsnEv(&ray)){
                Vec3 hit;_ZN9dBgCh_Lin10GetClsnPosEv(&hit,&ray);
                const double length=lengthFrom(a,hit),scale=length>32*4096?1-32*4096/length:0;
                b={a.x+int((double(hit.x)-a.x)*scale),a.y+int((double(hit.y)-a.y)*scale),a.z+int((double(hit.z)-a.z)*scale)};
            }
            _ZN9dBgCh_LinD1Ev(&ray);return b;
        };
        static const dCamera_c *tightCamera=nullptr;
        static double tightYaw=0,tightGoal=0;
        static unsigned long long tightTick=0;static Vec3 lastAnchor={0,0,0};
        const double nativeYaw=std::atan2(dz,dx);
        auto difference=[](double a,double b){return std::atan2(std::sin(a-b),std::cos(a-b));};
        if(tightCamera!=camera || lengthFrom(anchor,lastAnchor)>2000*4096.0){tightCamera=camera;tightActive=false;}
        lastAnchor=anchor;
        const bool cramped=lengthFrom(anchor,end)<300*4096.0;
        if(cramped || tightActive){
            const auto *position=reinterpret_cast<const s32 *>(player+0x5c);
            Vec3 body={position[0],position[1]+100*4096,position[2]};
            const double radius=std::min(distance,650*4096.0);
            auto eyeAt=[&](double yaw){return solidEye(body,{body.x+int(std::cos(yaw)*radius),body.y+100*4096,body.z+int(std::sin(yaw)*radius)});};
            if(!tightActive){tightActive=true;tightYaw=nativeYaw;tightGoal=nativeYaw;tightTick=ntr::rt_frame();}
            if(cramped && lengthFrom(body,eyeAt(tightGoal))<350*4096.0){
                double best=-1e30;const double previousGoal=tightGoal;
                for(int i=-4;i<=4;++i){
                    const double yaw=nativeYaw+i*0.7853981633974483;
                    const double score=lengthFrom(body,eyeAt(yaw))/4096.0-35*std::abs(difference(yaw,nativeYaw))-25*std::abs(difference(yaw,previousGoal));
                    if(score>best){best=score;tightGoal=yaw;}
                }
            }
            if(!cramped && lengthFrom(anchor,end)>450*4096.0)tightGoal=nativeYaw;
            const auto tick=ntr::rt_frame();const double step=0.04*std::min<unsigned long long>(4,tick>=tightTick?tick-tightTick:1);tightTick=tick;
            tightYaw+=std::clamp(difference(tightGoal,tightYaw),-step,step);
            if(!cramped && std::abs(difference(nativeYaw,tightYaw))<0.02)tightActive=false;
            if(tightActive){
                end=eyeAt(tightYaw);view[0]=body.x;view[1]=body.y;view[2]=body.z;
                const int renderedAngle=int(std::lround((1.5707963267948966-tightYaw)*65536.0/6.283185307179586));
                const int originalAngle=int(camera->mAngleY)+*reinterpret_cast<const short *>(reinterpret_cast<const char *>(camera)+0x188);
                const int offset=((renderedAngle-originalAngle+32768)&0xffff)-32768;
                pc_camera_set_movement_yaw_offset(static_cast<short>(offset),1);
                static unsigned long long lastTightTrace=0;
                if(std::getenv("SM64DS_PC_CAMERA_ZOOM_TRACE") && tick>=lastTightTrace+30){
                    lastTightTrace=tick;
                    std::fprintf(stderr,"[camera tight] tick=%llu yaw=%.5f goal=%.5f clearance=%.2f movement=%d\n",tick,tightYaw,tightGoal,lengthFrom(body,end)/4096.0,offset);
                }
            }
        }
    }
    // Recover only a radius already accepted in this genuine idle session.
    // Keep the current direction and all prior camera/control decisions.
    {
        const Vec3 idle_anchor={view[0],view[1],view[2]};
        const double ix=double(end.x)-idle_anchor.x,iy=double(end.y)-idle_anchor.y,iz=double(end.z)-idle_anchor.z;
        const double accepted_radius=std::sqrt(ix*ix+iy*iy+iz*iz)/4096.0;
        float movement_x=0,movement_y=0;
        ntr::input_left_stick(&movement_x,&movement_y);
        // Use the production per-axis camera response for intent detection;
        // radial movement deadzones would misclassify diagonal right-stick noise.
        ntr::FreeCameraResponse idle_camera_input;
        const auto camera_intent=idle_camera_input.update(input.right_x,input.right_y,settings,1.0/60.0,input.camera_turn);
        // Player.h pins mMeshClsn at0x380. Use its existing native ABI accessors;
        // dBgPi.h identifies actor-owned supports through owner/colliderIdx.
        const void *mesh=player+0x380;
        const auto *floor=static_cast<const dBgPi *>(_ZNK10dBgCh_Actr14GetFloorResultEv(mesh));
        const auto *position=reinterpret_cast<const s32 *>(player+0x5c);
        ntr::PresetIdleObservation sample;
        sample.identity={reinterpret_cast<uintptr_t>(camera),reinterpret_cast<uintptr_t>(player),
            reinterpret_cast<uintptr_t>(camera->mState),floor?reinterpret_cast<uintptr_t>(floor->collider):0,
            (static_cast<unsigned>(data_0209f2f8)<<8)|player[0xcc],unsigned(player[0x6d9]),unsigned(player[0x6db]),
            unsigned(settings.camera_zoom),unsigned(settings.camera_mode)};
        sample.player_x=position[0];sample.player_z=position[2];
        // dActor_c.h: mHorzSpeed0x98. Player.h: mIsAirborne0x6de,
        // mRidingShell0x354, mGrabbedByActor0x35c, mAttachedActor0x364.
        // Grounded gravity can keep mVertSpeed negative; it is not an idle test.
        sample.horz_speed=*reinterpret_cast<const s32 *>(player+0x98);
        sample.gameplay=pc_camera_gameplay(camera);
        sample.controls.left_x=movement_x;sample.controls.left_y=movement_y;
        sample.controls.right_x=static_cast<float>(camera_intent.yaw);sample.controls.right_y=static_cast<float>(camera_intent.pitch);
        sample.controls.held=static_cast<uint16_t>((~ntr::input_keyinput())&0x0fffu);
        sample.controls.preset_turn=input.camera_preset_turn;sample.controls.camera_turn=input.camera_turn;
        sample.controls.mouse_dx=mouse_dx;sample.controls.mouse_dy=mouse_dy;
        sample.controls.zoom_pressed=input.camera_zoom_pressed;sample.controls.mode_pressed=input.camera_mode_pressed;
        sample.grounded=_ZNK10dBgCh_Actr10IsOnGroundEv(mesh)!=0;sample.airborne=player[0x6de]!=0;
        sample.attached=*reinterpret_cast<const s32 *>(player+0x354)!=0 ||
            *reinterpret_cast<const s32 *>(player+0x35c)!=0 || *reinterpret_cast<const s32 *>(player+0x364)!=0;
        sample.static_support=floor && floor->colliderIdx<24 && floor->collider && !floor->owner;
        sample.accepted_radius=accepted_radius;
        const bool was_active=idle_radius_policy.active();
        const auto hold=idle_radius_policy.request(sample);
        bool short_blocked=false,solid_checked=false,solid_blocked=false,adopted=false;
        if(hold.active && hold.radius>accepted_radius) {
            const double scale=hold.radius/accepted_radius;
            Vec3 candidate={idle_anchor.x+static_cast<int>(ix*scale),
                idle_anchor.y+static_cast<int>(iy*scale),idle_anchor.z+static_cast<int>(iz*scale)};
            dBgCh_Lin short_ray;
            _ZN9dBgCh_LinC1Ev(&short_ray);func_0200897c(camera,&short_ray);
            _ZN9dBgCh_Lin13SetObjAndLineERK7Vector3S2_P8dActor_c(&short_ray,&end,&candidate,nullptr);
            short_blocked=_ZN9dBgCh_Lin10DetectClsnEv(&short_ray)!=0;
            _ZN9dBgCh_LinD1Ev(&short_ray);
            if(!short_blocked) {
                dBgCh_Lin solid_ray;solid_checked=true;
                _ZN9dBgCh_LinC1Ev(&solid_ray);
                applyVanishFilter(solid_ray);
                _ZN9dBgCh_Lin13SetObjAndLineERK7Vector3S2_P8dActor_c(&solid_ray,&idle_anchor,&candidate,nullptr);
                solid_blocked=_ZN9dBgCh_Lin10DetectClsnEv(&solid_ray)!=0;
                _ZN9dBgCh_LinD1Ev(&solid_ray);
            }
            if(!short_blocked && !solid_blocked) {end=candidate;adopted=true;}
            else idle_radius_policy.reject(accepted_radius);
        }
        static unsigned long long last_idle_trace=0;
        const auto idle_tick=ntr::rt_frame();
        if(std::getenv("SM64DS_PC_CAMERA_ZOOM_TRACE") &&
           (hold.latched || (was_active && !hold.active) || short_blocked || solid_blocked ||
            (hold.active && idle_tick>=last_idle_trace+30))) {
            last_idle_trace=idle_tick;
            const double fx=double(end.x)-idle_anchor.x,fy=double(end.y)-idle_anchor.y,fz=double(end.z)-idle_anchor.z;
            std::fprintf(stderr,"[camera idle radius] tick=%llu active=%d latched=%d accepted=%.9g held=%.9g short_blocked=%d solid_checked=%d solid_blocked=%d adopted=%d final=%.9g\n",
                static_cast<unsigned long long>(idle_tick),int(hold.active),int(hold.latched),accepted_radius,hold.radius,
                int(short_blocked),int(solid_checked),int(solid_blocked),int(adopted),std::sqrt(fx*fx+fy*fy+fz*fz)/4096.0);
        }
    }
    view[3]=end.x;view[4]=end.y;view[5]=end.z;
    const char *audit_flag=std::getenv("SM64DS_PC_POLYGON_AUDIT");
    if(audit_flag && audit_flag[0]=='1' && !audit_flag[1]) {
        const char *audit_path=std::getenv("SM64DS_PC_POLYGON_DUMP");
        const char *audit_when=std::getenv("SM64DS_PC_POLYGON_DUMP_TICK");
        if(audit_path && audit_path[0] && audit_when && audit_when[0]>='0' && audit_when[0]<='9') {
            char *parsed_end=nullptr;
            const auto dump_tick=std::strtoull(audit_when,&parsed_end,10);
            const auto audit_tick=ntr::rt_frame();
            // Presentation follows simulation; completed geometry can carry
            // an earlier camera tick. Match this bounded trace by owner/tick
            // to the exact camera metadata in the polygon sidecar.
            const auto first_tick=dump_tick>8?dump_tick-8:0;
            if(!*parsed_end && audit_tick>=first_tick && audit_tick<=dump_tick) {
                const unsigned tag=(static_cast<unsigned>(data_0209f2f8)<<8)|player[0xcc];
                std::fprintf(stderr,"[camera audit pose] tick=%llu owner=%llx tag=%u mode=%u option=%u blocked=%d vectors=fx12_native inputTarget=%d,%d,%d inputEye=%d,%d,%d nativeTarget=%d,%d,%d nativeEye=%d,%d,%d base=%d,%d,%d eye=%d,%d,%d target=%d,%d,%d distanceFloorNative=%.9g nativeDistanceNative=%.9g requestedDistanceNative=%.9g\n",
                    static_cast<unsigned long long>(audit_tick),static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(camera)),
                    tag,unsigned(settings.camera_mode),unsigned(settings.camera_zoom),int(blocked),
                    audit_input_view[0],audit_input_view[1],audit_input_view[2],audit_input_view[3],audit_input_view[4],audit_input_view[5],
                    target.x,target.y,target.z,native_eye.x,native_eye.y,native_eye.z,
                    start.x,start.y,start.z,end.x,end.y,end.z,view[0],view[1],view[2],
                    distance_floor/4096.0,native_distance/4096.0,distance/4096.0);
            }
        }
    }
    static unsigned long long last_view_trace=0;
    if (std::getenv("SM64DS_PC_CAMERA_ZOOM_TRACE") && ntr::rt_frame()>=last_view_trace+30) {
        last_view_trace=ntr::rt_frame();
        std::fprintf(stderr,"[camera zoom view] tick=%llu option=%u blocked=%d base=%d,%d,%d eye=%d,%d,%d target=%d,%d,%d\n",
            static_cast<unsigned long long>(ntr::rt_frame()),unsigned(settings.camera_zoom),int(blocked),
            start.x,start.y,start.z,end.x,end.y,end.z,view[0],view[1],view[2]);
    }
}

extern "C" void pc_camera_restore_after_inspection(void *object)
{
    auto *camera=static_cast<dCamera_c *>(object);
    if(camera && camera->mState == reinterpret_cast<dCamera_c::State *>(&data_0209b098))
        camera->ChangeState(reinterpret_cast<dCamera_c::State *>(&data_0209b008));
}
'''
    return text
