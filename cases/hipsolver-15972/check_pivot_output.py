"""Validate 32 distinct scoped rows from the standalone direct pivot probe."""
from pathlib import Path
import re
import sys

ROW = re.compile(r"^dtype=(f32|f64) kind=([0-7]) perm=(012|210)\b.* (MATCH|MISMATCH)$")
EXPECTED = {(t, str(k), p) for t in ("f32", "f64") for k in range(8) for p in ("012", "210")}

def verify(text):
    seen = {}
    for line in text.splitlines():
        if not line.startswith("dtype="):
            continue
        match = ROW.fullmatch(line)
        if not match:
            raise ValueError("Malformed result row")
        key = match.groups()[:3]
        if key in seen:
            raise ValueError(f"Duplicate result: {key}")
        seen[key] = match.group(4)
    if set(seen) != EXPECTED:
        raise ValueError(f"Expected 32 distinct combinations; got {len(seen)}")
    wrong = [k for k, status in seen.items() if status != "MATCH"]
    if wrong:
        raise ValueError(f"Nonmatching results: {wrong}")
    return len(seen)

if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("Usage: python check_pivot_output.py OUTPUT.txt")
    try:
        data = Path(sys.argv[1]).read_bytes()
        text = data.decode("utf-16" if data.startswith((b"\xff\xfe", b"\xfe\xff")) else "utf-8-sig")
        print(f"{verify(text)}/32 distinct direct pivot comparisons MATCH")
    except (OSError, UnicodeError, ValueError) as exc:
        sys.exit(f"FAIL: {exc}")
