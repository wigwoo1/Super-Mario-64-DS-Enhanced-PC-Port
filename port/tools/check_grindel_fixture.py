"""Validate the native Grindel bounce, turn and reverse movement."""
import argparse
import csv
from pathlib import Path
import re
import sys
from check_moneybags_yoshi_replay import valid_capture


def verify(case):
    if (case / "exit-code.txt").read_text().strip() != "0":
        raise ValueError("fixture did not exit cleanly")
    log = (case / "run.log").read_text(encoding="utf-8", errors="replace")
    if "[native audio] submission output_muted=1 nonzero_samples=0" not in log:
        raise ValueError("audio was not confirmed muted")
    match = re.search(r"\[grindel fixture\] uid=(\d+)", log)
    if not match or not int(match[1]):
        raise ValueError("Grindel did not spawn")
    uid = match[1]
    with (case / "grindel.csv").open(newline="", encoding="utf-8") as stream:
        rows = [tuple(map(int,row)) for row in csv.reader(stream) if len(row)==6 and row[1]==uid]
    states = []
    for row in rows:
        if not states or row[2] != states[-1]:
            states.append(row[2])
    turns = [i for i,state in enumerate(states) if state == 7]
    if not turns or states[:turns[0]+1] != [6,5,6,5,6,5,6,5,6,7]:
        raise ValueError("four bounces and turn missing")
    if states[turns[0]+1:turns[0]+4] != [6,5,6]:
        raise ValueError("post-turn bounce missing")
    turn = next(i for i,row in enumerate(rows) if row[2]==7)
    before, pivot, after = rows[0], rows[turn], rows[-1]
    forward = [pivot[k]-before[k] for k in (3,5)]
    backward = [after[k]-pivot[k] for k in (3,5)]
    if sum(a*b for a,b in zip(forward,backward)) >= 0:
        raise ValueError("horizontal direction did not reverse")
    with (case / "actor-render.csv").open(newline="", encoding="utf-8") as stream:
        visible = any(r["actor"]=="162" and r["uid"]==uid and int(r["triangles"])>0
                      and float(r["right"])>float(r["left"]) and float(r["bottom"])>float(r["top"])
                      for r in csv.DictReader(stream))
    if not visible:
        raise ValueError("native render missing")
    if not any(valid_capture(p) for p in case.glob("frame-*.png")):
        raise ValueError("no valid screenshot")


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case",type=Path)
    args=parser.parse_args()
    try:
        verify(args.case)
    except (OSError, ValueError, KeyError, StopIteration) as error:
        print(f"FAIL: {error}",file=sys.stderr)
        return 1
    print("PASS: Grindel bounced four times, turned, reversed and rendered muted")
    return 0


if __name__=="__main__":
    sys.exit(main())
