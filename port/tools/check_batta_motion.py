"""Check the isolated native BATTA_BLOCK motion replay."""
import argparse
import re
from pathlib import Path


def verify(case):
    case = Path(case)
    if (case / "exit-code.txt").read_text().strip() != "0":
        raise ValueError("game did not exit successfully")
    log = (case / "run.log").read_text(encoding="utf-8", errors="replace")
    if "[native audio] submission output_muted=1 nonzero_samples=0" not in log:
        raise ValueError("audio mute was not verified")
    spawn = re.search(r"\[batta fixture\] uid=(\d+)", log)
    if not spawn or int(spawn[1]) == 0:
        raise ValueError("native fixture did not spawn")
    uid = spawn[1]
    if f"[batta init] uid={uid}" not in log or f"[batta state] uid={uid} state=0" not in log:
        raise ValueError("native initialization or state entry missing")
    rows = [(int(y), int(speed), int(hit)) for who, y, speed, hit in re.findall(
        r"\[batta motion\] uid=(\d+) y=(-?\d+) speed=(-?\d+) hit=(\d+)", log
    ) if who == uid]
    rising = next((i for i in range(1, len(rows))
                   if rows[i][0] > rows[i-1][0] and rows[i][1] > 0), None)
    if rising is None:
        raise ValueError("no upward motion")
    falling = next((i for i in range(rising + 1, len(rows))
                    if rows[i][0] < rows[i-1][0] and rows[i][1] < 0), None)
    if falling is None or not any(hit for _, _, hit in rows[falling + 1:]):
        raise ValueError("no downward motion followed by ground contact")
    return {"uid": int(uid), "motion_samples": len(rows), "peak_y": max(y for y, _, _ in rows)}


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("case")
    print(verify(parser.parse_args().case))
