#!/usr/bin/env python3
"""Translation / review progress (AGENTS.md §6).

    tools/progress.py                     print current numbers
    tools/progress.py --record "작업"      also append a row to reports/PROGRESS.md

번역률  = entries with a Korean translation (legacy 2014 ones included)
검수율  = entries carrying '#ko-verified: 0.35.0' (checked against 0.35.0)
Remaining = entries without translation, entries not yet verified, and the
English word count of everything not yet verified.
"""
from __future__ import annotations

import argparse
import datetime as dt
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from dcss_db import parse_file, hangul_ratio  # noqa: E402
from coverage import EN, KO, SECTIONS, SKIP, verified_keys  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "reports" / "PROGRESS.md"


def measure():
    tot = {"entries": 0, "translated": 0, "verified": 0,
           "words": 0, "words_unverified": 0}
    per_section = {}
    for sec in SECTIONS:
        s = {"entries": 0, "translated": 0, "verified": 0}
        for en_path in sorted((EN / sec).glob("*.txt")):
            if f"{sec}/{en_path.name}" in SKIP:
                continue
            en = parse_file(en_path)
            ko_path = KO / sec / en_path.name
            ko = parse_file(ko_path) if ko_path.exists() else None
            ver = verified_keys(ko_path)
            for k, e in en.entries.items():
                if not e.value.strip():
                    continue
                words = len(e.value.split())
                s["entries"] += 1
                tot["words"] += words
                has = ko is not None and k in ko.entries and \
                    hangul_ratio(ko.entries[k].value) >= 0.5
                if has:
                    s["translated"] += 1
                if has and k in ver:
                    s["verified"] += 1
                else:
                    tot["words_unverified"] += words
        per_section[sec] = s
        for x in ("entries", "translated", "verified"):
            tot[x] += s[x]
    return tot, per_section


def pct(a, b):
    return f"{a * 100 / b:.1f}%" if b else "-"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--record", metavar="TASK")
    a = ap.parse_args()
    tot, sec = measure()
    n = tot["entries"]
    print(f"번역률 {pct(tot['translated'], n)} ({tot['translated']}/{n}), "
          f"검수율 {pct(tot['verified'], n)} ({tot['verified']}/{n}), "
          f"미번역 {n - tot['translated']}, 미검수 {n - tot['verified']}, "
          f"미검수 영문 단어 {tot['words_unverified']:,}/{tot['words']:,}")
    for name, s in sec.items():
        print(f"  {name:9s} 번역 {pct(s['translated'], s['entries']):>6s}  "
              f"검수 {pct(s['verified'], s['entries']):>6s}  ({s['entries']} 항목)")
    if a.record:
        if not OUT.exists():
            OUT.write_text(
                "# 진척 기록\n\n> `tools/progress.py --record` 가 작업마다 한 줄씩 추가한다 (AGENTS.md §6).\n\n"
                "| 일시 (KST) | 작업 | 커밋 | 번역률 | 검수율 | 미번역 항목 | 미검수 항목 | 미검수 영문 단어 |\n"
                "|---|---|---|---:|---:|---:|---:|---:|\n", encoding="utf-8")
        now = dt.datetime.now(dt.timezone(dt.timedelta(hours=9))).strftime("%Y-%m-%d %H:%M")
        try:
            rev = subprocess.check_output(["git", "-C", str(ROOT), "rev-parse", "--short", "HEAD"],
                                          text=True).strip()
        except Exception:
            rev = "-"
        row = (f"| {now} | {a.record} | {rev} | {pct(tot['translated'], n)} | "
               f"{pct(tot['verified'], n)} | {n - tot['translated']:,} | "
               f"{n - tot['verified']:,} | {tot['words_unverified']:,} |\n")
        with open(OUT, "a", encoding="utf-8") as f:
            f.write(row)
        print("recorded ->", OUT.relative_to(ROOT))


if __name__ == "__main__":
    main()
