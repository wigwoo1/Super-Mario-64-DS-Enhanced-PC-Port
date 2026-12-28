"""Extract two original methods for an isolated native contract test."""
import argparse
from pathlib import Path


def extract(text, signature):
    if text.count(signature) != 1:
        raise ValueError(f"Expected one definition of {signature}")
    start = text.index(signature)
    opening = text.index("{", start + len(signature))
    depth = 0
    for pos in range(opening, len(text)):
        if text[pos] == "{":
            depth += 1
        elif text[pos] == "}":
            depth -= 1
            if depth == 0:
                return text[start:pos + 1] + "\n"
    raise ValueError(f"Unterminated definition: {signature}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("player", type=Path)
    parser.add_argument("moneybags", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    methods = extract(args.player.read_text(encoding="utf-8"), "int Player::IsCollectingCap()")
    methods += extract(args.moneybags.read_text(encoding="utf-8"),
                       "void daGmch_c::OnTurnIntoEgg(Player &player)")
    args.output.write_text(methods, encoding="utf-8")
