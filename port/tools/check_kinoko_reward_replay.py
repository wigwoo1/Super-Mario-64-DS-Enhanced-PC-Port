"""Check the isolated native Mega Mushroom reward-chain replay."""
import argparse
import re
from pathlib import Path

def verify(text):
    if "[native audio] output_muted=1" not in text or "nonzero_samples=0" not in text:
        raise ValueError("muted output was not verified")
    events = re.findall(r"\[kinoko QA\] (approached tag|linked pile hit uid|overlap mushroom|native mega state)=(\d+)", text)
    expected = ["approached tag", "linked pile hit uid", "overlap mushroom", "native mega state"]
    if [name for name, value in events] != expected or events[-1][1] != "1":
        raise ValueError("expected one linked hit, spawned mushroom overlap and native mega state")
    return events

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    args = parser.parse_args()
    print("PASS:", verify(args.log.read_text(errors="replace")))
