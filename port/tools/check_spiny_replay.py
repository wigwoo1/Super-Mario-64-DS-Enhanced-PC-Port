"""Verify the staged native Lakitu-to-Spiny lifecycle from a muted replay."""
import argparse
from pathlib import Path
import re

def check(case):
    log=(case/"run.log").read_text(errors="replace")
    assert "submission output_muted=1 nonzero_samples=0" in log, "audio not muted"
    assert "[lakitu near QA]" in log and "[native Lakitu throw]" in log, "no staged throw"
    created=re.search(r"\[lakitu spiny QA\] tick=(\d+) uid=(\d+)",log)
    assert created, "no Spiny observed"
    uid=int(created[2])
    rows=[tuple(map(int,m.groups())) for m in re.finditer(
        r"\[native Spiny behavior\] tick=(\d+) uid=(\d+) state=(\d+) pos=(-?\d+),(-?\d+),(-?\d+) ground=(\d+)",log)]
    rows=[r for r in rows if r[1]==uid]
    assert any(r[2]==0 for r in rows), "no initial spin"
    walking=[r for r in rows if r[2]==1 and r[6]!=0]
    assert len(walking)>=2, "no sustained grounded walk"
    assert len({(r[3],r[5]) for r in walking})>=2, "no horizontal movement"
    print(f"PASS: Spiny {uid} spawned, spun, landed and walked; first grounded sample {walking[0][0]}.")
    print("Staged player hold only; natural route and combat remain unverified.")

def check_combat(case):
    check(case)
    log=(case/"run.log").read_text(errors="replace")
    attack=re.search(r"\[spiny attack QA\] tick=(\d+) uid=(\d+)",log)
    assert attack, "no player attack"
    uid=int(attack[2])
    tail=log[attack.start():]
    states=[int(m[1]) for m in re.finditer(
        r"\[native Spiny state\] uid="+str(uid)+r" state=(\d+)",tail)]
    assert 2 in states, "no native chase response after attack"
    assert 1 in states[states.index(2)+1:], "no return to walking"
    print(f"PASS: attack on Spiny {uid} triggered native chase and recovery.")

def check_natural(case):
    log=(case/"run.log").read_text(errors="replace")
    assert "submission output_muted=1 nonzero_samples=0" in log, "audio not muted"
    landing=re.search(r"\[carpet reboard\] landed-platform tick=(\d+)",log)
    attack=re.search(r"\[natural Spiny punch\] tick=(\d+) uid=(\d+)",log)
    assert landing and attack and landing.start()<attack.start(), "no carpet landing and approach"
    assert "[lakitu near QA]" not in log and "[spiny attack QA]" not in log, "staged encounter"
    uid=attack[2]
    throws=list(re.finditer(r"\[native Lakitu throw\] uid=\d+",log[:attack.start()]))
    assert throws, "no native Lakitu throw before the approach"
    spin=re.search(r"\[native Spiny state\] uid="+uid+r" state=0\b",
                   log[throws[-1].end():attack.start()])
    assert spin, "target Spiny did not enter its thrown state after the native throw"
    tail=log[attack.start():]
    assert re.search(r"\[native player transition\] tick=\d+ old=St_Walk_Main new=St_PunchKick_Main",tail), "player never punched"
    states=[int(m[1]) for m in re.finditer(r"\[native Spiny state\] uid="+uid+r" state=(\d+)",tail)]
    assert 2 in states and 1 in states[states.index(2)+1:], "Spiny did not chase and recover"
    print(f"PASS: input-only carpet approach, native player punch and Spiny {uid} chase/recovery.")

def check_cycle(case):
    check_combat(case)
    log=(case/"run.log").read_text(errors="replace")
    events=list(re.finditer(r"\[native lava bridge lifecycle\] (exit-request|castle-return|painting-approach|original-course-reentry) tick=(\d+)",log))
    assert [m[1] for m in events[:4]]==["exit-request","castle-return","painting-approach","original-course-reentry"], "incomplete re-entry"
    created=list(re.finditer(r"\[lakitu spiny QA\] tick=(\d+) uid=(\d+)",log))
    assert len(created)>=2 and created[0][2]!=created[1][2], "no fresh second Spiny"
    assert created[0].start()<events[0].start()<events[3].start()<created[1].start(), "unexpected encounter order"
    uid=created[1][2]
    tail=log[created[1].end():]
    attacks=list(re.finditer(r"\[spiny attack QA\] tick=\d+ uid="+uid+r"\b",tail))
    assert attacks, "no second encounter attack"
    states=[int(m[1]) for m in re.finditer(r"\[native Spiny state\] uid="+uid+r" state=(\d+)",tail[attacks[0].start():])]
    assert 2 in states and 1 in states[states.index(2)+1:], "second Spiny did not chase and recover"
    print(f"PASS: course re-entry spawned fresh Spiny {uid}; staged attack triggered chase and recovery.")

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case",type=Path)
    parser.add_argument("--combat",action="store_true")
    parser.add_argument("--cycle",action="store_true")
    parser.add_argument("--natural",action="store_true")
    args=parser.parse_args()
    (check_natural if args.natural else check_cycle if args.cycle else check_combat if args.combat else check)(args.case)
