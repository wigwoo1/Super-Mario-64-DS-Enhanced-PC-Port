"""Add an opt-in, read-only observation around the native walking update."""


def transform(text):
    start = text.index("int Player::St_Walk_Main()")
    end = text.find("// @symbol", start + 1)
    if end < 0:
        end = len(text)
    body = text[start:end]
    call = "    if (func_ov002_020d3b9c(((char*)this))) return 1;"
    if body.count(call) != 1:
        raise ValueError("Player walking update changed")
    body = body.replace(call, """
    const int classic_probe_speed = mHorzSpeed;
    const int classic_probe_yaw = mAngleY;
""" + call + """
    // Developer-only flat-ground speed experiment. Keep the native state
    // transition and steering logic. The unit calibration is provisional.
    const int classic_stick = int(*reinterpret_cast<const s16 *>(
        reinterpret_cast<const char *>(data_0209f4a0)+gActivePlayerSlot*0x18));
    const bool classic_setting=ntr::video_get_settings().classic_physics;
    const bool classic_mode=pc_classic::experiment_enabled("CODEX_CLASSIC_WALK_EXPERIMENT",classic_setting);
    const bool classic_slope_mode=pc_classic::experiment_enabled("CODEX_CLASSIC_SLOPE_EXPERIMENT",classic_setting);
    if (classic_mode &&
        !classic_slope_mode &&
        pc_classic::experimental_walk_allowed(mCharacter, mIsAirborne != 0,
            mIsUnderwater != 0, mIsMega != 0, mRidingShell != 0,
            mStateFlags, classic_stick)) {
        extern int Player_ScaleByCharFactor(void *, int);
        const int classic_target = Player_ScaleByCharFactor(this, 0x14000);
        mHorzSpeed = pc_classic::experimental_walk_speed(classic_probe_speed, classic_target, classic_stick);
        if (std::getenv("CODEX_CLASSIC_WALK_PROBE") && ntr::rt_frame()%5==0)
            std::fprintf(stderr, "[classic walk experiment] tick=%llu before=%d target=%d stick=%d after=%d\\n",
                static_cast<unsigned long long>(ntr::rt_frame()),classic_probe_speed,
                classic_target,classic_stick,mHorzSpeed);
    }
    if (std::getenv("CODEX_CLASSIC_WALK_PROBE") && ntr::rt_frame()%5==0)
        std::fprintf(stderr,
            "[classic walk probe] tick=%llu character=%u slot=%u "
            "speed_before=%d speed_after=%d yaw_before=%d yaw_after=%d "
            "desired=%d stick=%d airborne=%u\\n",
            static_cast<unsigned long long>(ntr::rt_frame()),
            unsigned(mCharacter),unsigned(mPlayerNo),classic_probe_speed,mHorzSpeed,
            classic_probe_yaw,int(mAngleY),int(mDesiredAngleY),
            classic_stick,
            unsigned(mIsAirborne));
""", 1)
    return '#include "hal/classic_walk_experiment.h"\n#include "hal/classic_brake_motion.h"\n#include "hal/classic_settings.h"\n#include "ntr/video.h"\n' + text[:start] + body + text[end:]


def transform_walk_helper(text):
    """Replace only the experimental walking speed before native collision."""
    start = 'int func_ov002_020d3b9c(char *c)\n{'
    call = '  func_ov002_020d4d88(c, spd, acc);'
    if text.count(start) != 1 or text.count(call) != 1:
        raise ValueError('Player walking helper changed')
    text = text.replace(start, start + '''
  const int classic_before = *reinterpret_cast<int *>(c+0x98);''', 1)
    text = text.replace(call, call + '''
  // Native steering and state transitions have run. Replace the speed before
  // the native collision step, so DS slope acceleration is not applied twice.
  {
    const bool classic_setting=ntr::video_get_settings().classic_physics;
    const bool walk_mode=pc_classic::experiment_enabled("CODEX_CLASSIC_WALK_EXPERIMENT",classic_setting);
    const bool slope_mode=pc_classic::experiment_enabled("CODEX_CLASSIC_SLOPE_EXPERIMENT",classic_setting);
    Player *p=reinterpret_cast<Player *>(c);
    const int stick=int(*reinterpret_cast<const s16 *>(
        reinterpret_cast<const char *>(data_0209f4a0)+gActivePlayerSlot*0x18));
    if (walk_mode && slope_mode &&
        pc_classic::experimental_floor_valid(p->mFloorNormalX,p->mFloorNormalY,
          p->mFloorNormalZ,p->mFloorClass) &&
        pc_classic::experimental_walk_allowed(p->mCharacter,p->mIsAirborne!=0,
          p->mIsUnderwater!=0,p->mIsMega!=0,p->mRidingShell!=0,p->mStateFlags,stick)) {
      const int target=Player_ScaleByCharFactor(c,0x14000);
      const int nx=p->mFloorNormalX, ny=p->mFloorNormalY, nz=p->mFloorNormalZ;
      const int floor=p->mFloorClass;
      const unsigned short fy=static_cast<unsigned short>(p->mFloorAngle);
      const unsigned short facing=static_cast<unsigned short>(p->mPrevAngleY);
      const int after=pc_classic::experimental_walk_slope(classic_before,target,stick,
          nx,ny,nz,floor,fy,facing);
      p->mHorzSpeed=after;
      if (std::getenv("CODEX_CLASSIC_WALK_PROBE")) {
        static unsigned samples=0;
        if ((samples++ % 5)==0) std::fprintf(stderr,
          "[classic slope experiment] before=%d target=%d stick=%d nx=%d ny=%d nz=%d floor=%d fy=%u facing=%u after=%d\\n",
          classic_before,target,stick,nx,ny,nz,floor,unsigned(fy),unsigned(facing),after);
      }
    }
  }
  // Low-speed release only. Leave braking actions and state changes native.
  {
    const bool classic_setting=ntr::video_get_settings().classic_physics;
    const bool walk_mode=pc_classic::experiment_enabled("CODEX_CLASSIC_WALK_EXPERIMENT",classic_setting);
    const bool stop_mode=pc_classic::experiment_enabled("CODEX_CLASSIC_STOP_EXPERIMENT",classic_setting);
    Player *p=reinterpret_cast<Player *>(c);
    const int stick=int(*reinterpret_cast<const s16 *>(
        reinterpret_cast<const char *>(data_0209f4a0)+gActivePlayerSlot*0x18));
    if (walk_mode && stop_mode &&
        stick==0 && p->mCharacter==0 && !p->mIsAirborne && !p->mIsUnderwater &&
        !p->mIsMega && !p->mRidingShell && !(p->mStateFlags & 0xc) &&
        pc_classic::experimental_floor_valid(p->mFloorNormalX,p->mFloorNormalY,
          p->mFloorNormalZ,p->mFloorClass)) {
      const int target=Player_ScaleByCharFactor(c,0x14000);
      if (target>0) {
        const float ratio=float(target)/32.0f;
        const float speed=classic_before/ratio;
        if (pc_classic::begin_stop_action(speed,p->mFloorNormalY/4096.0f)==
            pc_classic::StopAction::Decelerating) {
          const auto result=pc_classic::decelerating_speed(speed);
          p->mHorzSpeed=int(std::lround(result.speed*ratio));
          if (std::getenv("CODEX_CLASSIC_STOP_PROBE")) {
            static unsigned samples=0;
            if ((samples++ % 5)==0) std::fprintf(stderr,
              "[classic stop experiment] before=%d target=%d after=%d\\n",
              classic_before,target,p->mHorzSpeed);
          }
        }
      }
    }
  }''', 1)
    # The generated C helper is enclosed in extern "C" by the build tool.
    return ('extern "C++" {\n#include "Player.h"\n#include "hal/classic_walk_experiment.h"\n#include "hal/classic_brake_motion.h"\n#include "hal/classic_settings.h"\n#include "ntr/video.h"\n'
            '#include <cstdlib>\n#include <cstdio>\n}\n' + text)
