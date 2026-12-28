#include <cstdio>

struct Vector3 { int x, y, z; };
struct Collision { unsigned otherOwner = 0, hitFlags = 0; };
struct Player {
    unsigned actorID = 191;
    int mIsMetal = 0, shell = 0, jumped = 0, megaKills = 0;
    int mPosX = 0, mPosY = 0, mPosZ = 0;
    int IsOnShell() { return shell; }
    void IncMegaKillCount() { ++megaKills; }
};
static Player player;
static bool exists, egg;
static int sounds, spawned, poofs, deaths, bounces, hurts, bounceSpeed, coinCount;
static Vector3 coinPos;
struct dActor_c {
    static void *FindWithID(unsigned id) { return exists && id == 1 ? &player : nullptr; }
};
struct Sound {
    static void PlayBank0(int id, Vector3 &) { sounds += id == 9 ? 1 : 100; }
};
enum { ACTOR_PLAYER = 191, MFLAG_YOSHI_MOUTH_A = 0x20000, HIT_MEGA_CHARACTER = 0x10 };
static int FindEgg(Collision &) { return egg; }
static int JumpedOnByPlayer(Collision &, Player &p) { return p.jumped; }
static short Vec3_HorzAngle(void *, void *) { return 1234; }
static void _ZN6Player6BounceE5Fix12IiE(void *, int speed) { ++bounces; bounceSpeed = speed; }
static void _ZN6Player4HurtERK7Vector3j5Fix12IiEjjj(void *, int *, int, int, int, int, int) { ++hurts; }
static void _ZN8dActor_c10SpawnCoinsERK7Vector3j5Fix12IiEs(void *, const Vector3 &p, unsigned n, int, short) {
    ++spawned; coinCount = n; coinPos = p;
}
struct daGmch_c {
    Collision mdCcAc_c;
    int mCamSpacePosX = 0, mPosX = 11, mPosY = 22, mPosZ = 33;
    unsigned mFlags = 0;
    int mStateIndex = 1, mPrevAngleY = 0, mAngleY = 0, state = -1;
    void SetState(int s) { state = s; }
    void PoofDust() { ++poofs; }
    void KillAndTrackInDeathTable() { ++deaths; }
    void SpawnCoinsAndDie();
    void CheckPlayerContact();
};
#include "moneybags_contact_contract_methods.h"

int main() {
    for (unsigned flags = 0; flags <= 0xfffff; ++flags) {
        for (int mode = 0; mode < 11; ++mode) {
            player = Player{};
            exists = mode != 10; egg = mode == 1;
            sounds = spawned = poofs = deaths = bounces = hurts = bounceSpeed = coinCount = 0;
            coinPos = {};
            daGmch_c actor;
            actor.mdCcAc_c.otherOwner = mode == 0 ? 0 : 1;
            actor.mdCcAc_c.hitFlags = flags;
            actor.mFlags = mode == 2 ? MFLAG_YOSHI_MOUTH_A : 0;
            player.shell = mode == 3; player.mIsMetal = mode == 4;
            player.jumped = mode == 5 || mode == 6;
            actor.mStateIndex = mode == 6 ? 0 : mode == 9 ? 7 : 1;
            player.actorID = mode == 7 ? 0 : ACTOR_PLAYER;
            actor.CheckPlayerContact();
            bool mouth = mode == 2;
            bool valid = mode >= 2 && mode <= 9 && mode != 7;
            bool direct = mode == 1 || (valid && !mouth &&
                ((flags & 0x66fe0) || player.shell || player.mIsMetal));
            bool mega = !direct && !mouth && valid && (flags & 0x10);
            bool bounce = !direct && !mouth && !mega && mode == 5;
            bool payout = direct || bounce;
            bool hurt = valid && !mouth && !direct && !mega &&
                !bounce && actor.mStateIndex != 0 && actor.mStateIndex != 7;
            if (spawned != int(payout) || sounds != int(direct) || poofs != int(payout) ||
                deaths != int(payout) || (payout && (coinCount != 5 || coinPos.x != 11 ||
                coinPos.y != 22 || coinPos.z != 33)) || bounces != int(bounce) ||
                (bounce && bounceSpeed != 0x28000) || hurts != int(hurt) ||
                player.megaKills != int(mega) || actor.state != (mouth ? 6 : mega ? 8 : -1)) {
                std::fprintf(stderr, "Contact mismatch flags=%u mode=%d\n", flags, mode);
                return 1;
            }
        }
    }
    return 0;
}



