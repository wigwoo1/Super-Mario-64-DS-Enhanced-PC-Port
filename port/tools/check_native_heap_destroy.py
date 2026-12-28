"""Run the native executable's isolated child-heap destruction regression."""
import os
from pathlib import Path
import subprocess
import sys


def main():
    executable = Path(sys.argv[1])
    if not executable.is_file():
        print("Native game target is not built. Build sm64ds_pc to run this check.")
        return 77
    marker = b"[native heap destroy test] PASS"
    if marker not in executable.read_bytes():
        print("Native game executable is out of date or lacks the heap test.")
        return 1
    env = os.environ.copy()
    env["SM64DS_PC_TEST_HEAP_DESTROY"] = "1"
    result = subprocess.run([str(executable.resolve())], env=env, capture_output=True,
                            timeout=30, check=False)
    if result.returncode or marker not in result.stderr:
        print(result.stderr.decode(errors="replace"))
        print(f"Native heap check failed with exit code {result.returncode}.")
        return 1
    print("PASS: three native child heaps released their parent allocations.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
