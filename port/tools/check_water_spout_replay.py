"""Verify native Docks water-spout ring scoring and Star creation in a muted replay."""
import argparse
import csv
import hashlib
import json
import re
from pathlib import Path


def verify(case):
    config = json.loads((case / "test-config.json").read_text(encoding="utf-8-sig"))
    with (case / "sm64ds_pc.exe").open("rb") as f:
        digest = hashlib.file_digest(f, "sha256").hexdigest()
    log = (case / "run.log").read_text(encoding="utf-8", errors="replace")
    scores = [tuple(map(int, m)) for m in re.findall(
        r"\[native water spout score\] uid=(\d+) ring=(\d+) count=(\d+)", log)]
    rewards = re.findall(r"\[native water spout reward\] uid=(\d+) count=(\d+)", log)
    passed = {}
    with (case / "aquatic.csv").open(encoding="utf-8-sig") as f:
        for row in csv.reader(f):
            if len(row) >= 5 and row[0].isdigit() and row[1:3] == ["passed", "244"]:
                passed[int(row[3])] = int(row[0])
    assert len(scores) == 5 and [s[2] for s in scores] == [1, 2, 3, 4, 5], scores
    assert len({s[0] for s in scores}) == 1 and len({s[1] for s in scores}) == 5
    assert all(s[1] in passed for s in scores), "missing native passed-ring events"
    assert [passed[s[1]] for s in scores] == sorted(passed[s[1]] for s in scores)
    assert rewards == [(str(scores[0][0]), "10")], rewards
    stars = {}
    with (case / "rewards.csv").open(encoding="utf-8-sig", newline="") as f:
        for row in csv.DictReader(f):
            if (row["kind"] == "178" and row["param"] == "68"
                    and abs(int(row["x"]) - 7119 * 4096) < 200 * 4096
                    and abs(int(row["z"]) + 268 * 4096) < 200 * 4096):
                stars.setdefault(row["id"], int(row["tick"]))
    assert len(stars) == 1, stars
    assert next(iter(stars.values())) > passed[scores[-1][1]], stars
    assert digest == config["exe_sha256"].lower(), "executable hash mismatch"
    assert config["expected_level"] == 18 and config["menu_mission"] == 2
    assert (case / "exit-code.txt").read_text().strip() == "0"
    assert "output_muted=1 nonzero_samples=0" in log
    assert re.search(r"\[native audio\] shutdown [^\n]*errors=0", log)
    return {"status": "five rings scored and one Star spawned",
            "star_collection_verified": False, "executable_sha256": digest,
            "ring_ids": [s[1] for s in scores], "star_ids": list(stars)}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", type=Path)
    print(json.dumps(verify(parser.parse_args().case), indent=2))
