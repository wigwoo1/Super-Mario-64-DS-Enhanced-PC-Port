"""Extract the QA pursuit guard for a standalone contract test."""
import argparse
from pathlib import Path


def extract(source):
    start = "        // A pilot can circle forever without ever aligning for an attack."
    end = "        if (enemy) {"
    if source.count(start) != 1:
        raise ValueError("Moneybags pursuit guard start is missing or ambiguous")
    guard = source[source.index(start):].split(end, 1)
    if len(guard) != 2 or "moneybags-pursuit-timeout" not in guard[0]:
        raise ValueError("Moneybags pursuit guard end is missing")
    return guard[0]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.write_text(extract(args.source.read_text(encoding="utf-8")), encoding="utf-8")
