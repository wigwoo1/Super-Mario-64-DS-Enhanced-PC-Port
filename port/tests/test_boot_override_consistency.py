"""Catch a stale cached native boot closure after changing host overrides."""
import json
import pathlib
import re
import sys

cmake = pathlib.Path(sys.argv[1]).read_text(encoding='utf-8')
audit = json.loads(pathlib.Path(sys.argv[2]).read_text(encoding='utf-8'))
match = re.search(r'--host-overrides\s+(.*?)\s+--link-log', cmake, re.S)
if not match:
    sys.exit('Native boot host override list was not found')
configured = match[1].split()
recorded = audit['host_overrides']
if len(configured) != len(set(configured)) or sorted(configured) != sorted(recorded):
    sys.exit('Native boot override list differs from the generated audit. Regenerate the boot closure.')
print(f'PASS: {len(configured)} configured boot overrides match the generated audit')
