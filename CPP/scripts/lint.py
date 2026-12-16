#!/usr/bin/env python3
"""Small, explicit C++ style linter; compile warnings are checked by Makefile."""
from pathlib import Path
import re
import sys

root = Path(__file__).resolve().parents[1]
issues = []
sources = sorted(
    path for folder in ("structures", "storage", "app", "tests")
    for path in (root / folder).iterdir() if path.suffix in (".cpp", ".h")
)
for path in sources:
    text = path.read_text(encoding="utf-8")
    relative = path.relative_to(root)
    if not text.endswith("\n"):
        issues.append(f"{relative}: missing final newline")
    if path.suffix == ".h" and not re.search(r"#ifndef\s+\w+\s*\n#define\s+\w+", text):
        issues.append(f"{relative}: missing include guard")
    for i, line in enumerate(text.splitlines(), 1):
        if line != line.rstrip():
            issues.append(f"{relative}:{i}: trailing whitespace")
        if "\t" in line:
            issues.append(f"{relative}:{i}: hard tab")
        if re.search(r"\bgets\s*\(", line):
            issues.append(f"{relative}:{i}: unsafe gets()")
        if re.search(r"\(long long\)\s*(root|cur|node)\b", line):
            issues.append(f"{relative}:{i}: pointer converted to integer")
if issues:
    print("\n".join(issues))
    sys.exit(1)
print(f"Style linter: {len(sources)} C++ source/header files, 0 violations")
