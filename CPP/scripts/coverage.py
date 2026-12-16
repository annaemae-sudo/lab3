#!/usr/bin/env python3
"""Read GCC coverage counters and render a self-contained HTML line report."""
import argparse
import gzip
import html
import json
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("build")
parser.add_argument("--gcov", default="gcov")
parser.add_argument("--min", type=float, default=85)
args = parser.parse_args()
build = ROOT / args.build
counts = {}
# Collect only executable lines in the data structures and serialization.
with tempfile.TemporaryDirectory() as tmp:
    for obj in sorted(build.rglob("*.gcno")):
        if obj.parent.name not in {"structures", "storage", "tests"}:
            continue
        subprocess.run(
            [args.gcov, "-j", str(obj)], cwd=tmp, check=True,
            stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True,
        )
        for path in Path(tmp).glob("*.gcov.json.gz"):
            with gzip.open(path, "rt", encoding="utf-8") as file:
                data = json.load(file)
            for entry in data["files"]:
                source = Path(entry["file"])
                if source.is_absolute():
                    try:
                        source = source.relative_to(ROOT)
                    except ValueError:
                        continue
                if not source.parts or source.parts[0] not in {"structures", "storage"}:
                    continue
                if not (ROOT / source).is_file():
                    continue
                lines = counts.setdefault(source.as_posix(), {})
                for line in entry["lines"]:
                    n = line["line_number"]
                    lines[n] = lines.get(n, 0) + line["count"]
            path.unlink()

summary = []
for name, lines in sorted(counts.items()):
    covered = sum(c > 0 for c in lines.values())
    summary.append({"file": name, "covered": covered, "total": len(lines)})
total = sum(x["total"] for x in summary)
if not total:
    raise SystemExit("No coverage counters found")
covered = sum(x["covered"] for x in summary)
pct = 100 * covered / total
pass_threshold = pct >= args.min
report = ROOT.parent / "reports" / "cpp" / "coverage"
report.mkdir(parents=True, exist_ok=True)
(report / "summary.json").write_text(json.dumps({
    "covered": covered, "total": total, "percent": round(pct, 2),
    "threshold": args.min, "files": summary,
}, ensure_ascii=False, indent=2), encoding="utf-8")
css = """
body{font-family:system-ui,sans-serif;max-width:1100px;margin:32px auto;padding:0 20px;color:#192338;background:#f7f8fb}
h1{font-size:30px}h2{font-size:19px;margin-top:36px} .stat{font-size:36px;font-weight:bold;color:#126447}
table{width:100%;border-collapse:collapse;background:white}td,th{padding:9px 14px;text-align:left;border-bottom:1px solid #dfe4eb}
th{background:#e8edf5}a{color:#1555a3} .bar{height:12px;background:#dce4e1;max-width:480px;border-radius:4px;overflow:hidden}
.bar span{display:block;height:100%;background:#21a16b}.code td{padding:2px 8px;font-family:monospace;font-size:13px;white-space:pre}
.code{display:block;overflow:auto}.hit{background:#e1f3e7}.miss{background:#ffe5e5}.neutral{color:#697383}
.bad{color:#b92b2b}.caption{font-size:14px;color:#4b5563}.num{text-align:right}
"""
out = ['<!doctype html><html lang="ru"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">',
       '<title>ЛР3 — покрытие C++</title><style>'+css+'</style><body>',
       '<h1>ЛР №3. Покрытие кода C++</h1>',
       f'<div class="stat {"bad" if not pass_threshold else ""}">{pct:.2f}%</div>',
       f'<div class="bar"><span style="width:{pct}%"></span></div>',
       f'<p>{covered} из {total} исполняемых строк. Порог: {args.min:g}% — {"выполнен" if pass_threshold else "не выполнен"}.</p>',
       '<p class="caption">Источник: GCC gcov. Учтены все исполняемые строки классов и сериализации (structures/, storage/), включая заголовки. Тесты, демонстрационная оболочка и бенчмарки не входят в знаменатель.</p>',
       '<table><tr><th>Файл</th><th>Выполнено</th><th>Всего</th><th>Покрытие</th></tr>']
for idx, row in enumerate(summary):
    pc = f'{100 * row["covered"] / row["total"]:.2f}%' if row["total"] else "—"
    out.append(f'<tr><td><a href="#file{idx}">{html.escape(row["file"])}</a></td><td>{row["covered"]}</td><td>{row["total"]}</td><td>{pc}</td></tr>')
out.append('</table><p>Зелёные строки — выполнены; красные — не выполнены; серые — не учитываются gcov.</p>')
for idx, row in enumerate(summary):
    name = row["file"]
    out.append(f'<h2 id="file{idx}">{html.escape(name)}</h2><table class="code">')
    for num, line in enumerate((ROOT / name).read_text(encoding="utf-8").splitlines(), 1):
        count = counts[name].get(num)
        cls = "neutral" if count is None else "hit" if count else "miss"
        out.append(f'<tr class="{cls}"><td>{num}</td><td>{count if count is not None else ""}</td><td>{html.escape(line)}</td></tr>')
    out.append('</table><p><a href="#">К сводке</a></p>')
out.append('</body></html>')
(report / "index.html").write_text("\n".join(out), encoding="utf-8")
print(f"Coverage: {covered}/{total} lines ({pct:.2f}%), threshold {args.min:g}%")
for row in summary:
    print(f'{row["file"]}: {row["covered"]}/{row["total"]}')
if not pass_threshold:
    raise SystemExit(1)
