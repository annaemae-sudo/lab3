#!/usr/bin/env python3
"""Compute Go statement coverage from measured profile, then enforce threshold."""
import sys
from pathlib import Path

path = Path(sys.argv[1])
threshold = float(sys.argv[2])
lines = path.read_text(encoding="utf-8").splitlines()
if not lines or not lines[0].startswith("mode: "):
    raise SystemExit("Invalid Go coverage profile")
blocks = {}
for line in lines[1:]:
    location, statements, count = line.rsplit(" ", 2)
    statements, count = int(statements), int(count)
    # Merge repeated blocks, if any, before counting weighted statements.
    old_count, old_statements = blocks.get(location, (0, statements))
    if old_statements != statements:
        raise SystemExit("Inconsistent Go coverage profile")
    blocks[location] = (old_count + count, statements)
total = sum(statements for _, statements in blocks.values())
covered = sum(statements for count, statements in blocks.values() if count)
if not total:
    raise SystemExit("Empty Go coverage profile")
percent = covered * 100 / total
print(f"Go statement coverage: {covered}/{total} ({percent:.2f}%), minimum {threshold:g}%")
if percent < threshold:
    raise SystemExit(1)
