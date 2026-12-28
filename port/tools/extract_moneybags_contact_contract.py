from pathlib import Path
import sys
from extract_moneybags_cap_contract import extract

source = Path(sys.argv[1]).read_text(encoding="utf-8")
methods = ("void daGmch_c::SpawnCoinsAndDie()",
           "void daGmch_c::CheckPlayerContact()")
Path(sys.argv[2]).write_text("".join(extract(source, method) for method in methods), encoding="utf-8")
