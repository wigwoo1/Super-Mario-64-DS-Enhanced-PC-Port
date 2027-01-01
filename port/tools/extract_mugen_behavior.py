"""Extract the recovered MugenBGM behavior unchanged for host testing."""
import pathlib, sys
source, output = map(pathlib.Path, sys.argv[1:])
text = source.read_text(encoding="utf-8")
signature = "int daMugenBGM_c::Behavior()"
if text.count(signature) != 1:
    raise SystemExit("Expected exactly one MugenBGM behavior")
start = text.index(signature)
opening = text.index("{", start)
depth = 0
for end in range(opening, len(text)):
    depth += (text[end] == "{") - (text[end] == "}")
    if depth == 0:
        break
else:
    raise SystemExit("Unterminated behavior")
output.write_text(text[start:end+1] + "\n", encoding="utf-8")
