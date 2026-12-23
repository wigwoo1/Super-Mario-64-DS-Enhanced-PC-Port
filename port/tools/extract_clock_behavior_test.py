"""Extract the original clock behavior for the standalone native regression test."""
from pathlib import Path
import sys

source, output = map(Path, sys.argv[1:])
text = source.read_text(encoding="utf-8-sig")
start = text.index("int daObjClock_c::Behavior()")
end = text.index("// @symbol _ZN12daObjClock_c6RenderEv", start)
body = text[start:end].strip()
if body.count("data_0209f2c0 =") != 5:
    raise ValueError("Clock behavior changed; review the selector test")
output.write_text(body + "\n", encoding="utf-8")

