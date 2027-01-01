"""Extract the recovered original trigger unchanged for a host smoke test."""
import pathlib
import sys

source, output = map(pathlib.Path, sys.argv[1:])
text = source.read_text(encoding="utf-8")
signature = "void func_ov002_020b18f0(char* self)"
if text.count(signature) != 1:
    raise SystemExit("Expected exactly one original hundred-coin trigger")
start = text.index(signature)
opening = text.index("{", start)
depth = 0
for end in range(opening, len(text)):
    depth += (text[end] == "{") - (text[end] == "}")
    if depth == 0:
        break
else:
    raise SystemExit("Unterminated trigger")
output.write_text(text[start:end + 1] + "\n", encoding="utf-8")
