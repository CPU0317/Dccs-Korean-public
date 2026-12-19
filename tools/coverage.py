#!/usr/bin/env python3
"""Korean translation coverage & staleness report for DCSS text databases.

Status per English key:
  ok        translated, and the English text is unchanged since translation
  stale     translated, but the English text changed since the translation
            was made (or the baseline is unknown)  -> must be re-translated
  missing   no Korean entry -> game falls back to English
  orphan    Korean entry whose key no longer exists in 0.35.0 (dead data)

Usage:
  tools/coverage.py [--json reports/status.json] [--md reports/COVERAGE.md]
                    [--worklist reports/worklist]
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from dcss_db import parse_file, hangul_ratio  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
EN = ROOT / "reference" / "en"
BASE = ROOT / "reference" / "en_at_translation"
KO = ROOT / "translations" / "ko"
# translations/ko/<section>/<file> may carry a "verified" marker so that a
# re-translated entry is no longer reported as stale even though the 2014
# baseline differs.  Marker: a comment line '#ko-verified: 0.35.0' placed
# between '%%%%' and the key.
VERIFIED_MARK = "#ko-verified:"

SECTIONS = ("descript", "database", "strings")
# Files that are never shown to players (developer data) – excluded.
SKIP = {"database/randname.txt"}
# Entries intentionally left in the original language (song lyrics and
# copyrighted quotes): "<section>/<file>:<lowercased key>" per line.
KEEP_ORIGINAL = Path(__file__).resolve().parent / "keep_original.txt"


def keep_original() -> set[str]:
    if not KEEP_ORIGINAL.exists():
        return set()
    return {l.strip() for l in KEEP_ORIGINAL.read_text(encoding="utf-8").splitlines()
            if l.strip() and not l.startswith("#")}


def verified_keys(path: Path) -> set[str]:
    keys: set[str] = set()
    if not path.exists():
        return keys
    pending = False
    for line in path.read_text(encoding="utf-8").split("\n"):
        if line.startswith("%%%%"):
            pending = False
            continue
        if line.startswith(VERIFIED_MARK):
            pending = True
            continue
        if line.startswith("#"):
            continue
        if pending:
            keys.add(line.strip().lower())
            pending = False
    return keys


def analyse():
    result = {}
    kept = keep_original()
    for sec in SECTIONS:
        for en_path in sorted((EN / sec).glob("*.txt")):
            rel = f"{sec}/{en_path.name}"
            if rel in SKIP:
                continue
            en = parse_file(en_path)
            ko_path = KO / sec / en_path.name
            ko = parse_file(ko_path) if ko_path.exists() else None
            base_path = BASE / sec / en_path.name
            base = parse_file(base_path) if base_path.exists() else None
            verified = verified_keys(ko_path)
            rows = []
            for k, e in en.entries.items():
                if not e.value.strip():
                    status = "empty"   # nothing to translate
                elif f"{rel}:{k}" in kept and (ko is None or k not in ko.entries):
                    status = "ok"      # original kept on purpose (keep_original.txt)
                elif ko is None or k not in ko.entries:
                    status = "missing"
                elif k in verified:
                    status = "ok"
                elif base is None:
                    status = "ok"      # no legacy data: everything is new work
                elif k in base.entries and base.entries[k].value == e.value:
                    status = "ok"
                else:
                    status = "stale"
                if (status == "ok" and ko and k in ko.entries
                        and f"{rel}:{k}" not in kept
                        and hangul_ratio(ko.entries[k].value) < 0.5):
                    status = "untranslated"   # entry exists but is English
                rows.append({"key": e.key, "status": status,
                             "words": len(e.value.split())})
            orphans = [] if ko is None else [
                ko.entries[k].key for k in ko.entries if k not in en.entries]
            result[rel] = {"rows": rows, "orphans": orphans}
    return result


def summarise(result):
    tot = {"ok": 0, "stale": 0, "missing": 0, "untranslated": 0}
    words = dict(tot)
    per_file = []
    for rel, d in result.items():
        c = {s: 0 for s in tot}
        w = {s: 0 for s in tot}
        for r in d["rows"]:
            if r["status"] in c:
                c[r["status"]] += 1
                w[r["status"]] += r["words"]
        for s in tot:
            tot[s] += c[s]
            words[s] += w[s]
        n = sum(c.values())
        per_file.append((rel, n, c, w, len(d["orphans"])))
    return tot, words, per_file


def write_md(result, path: Path):
    tot, words, per_file = summarise(result)
    n = sum(tot.values())
    wn = sum(words.values())
    lines = [
        "# 한글화 커버리지 (텍스트 DB)",
        "",
        "> 자동 생성 파일 — `tools/coverage.py`가 만든다. 직접 수정하지 말 것.",
        "",
        f"- 대상 항목: **{n}**개 / 영문 단어 수 **{wn:,}**",
        f"- 완료(ok): **{tot['ok']}** ({tot['ok']*100/max(n,1):.1f}%) — "
        f"단어 기준 {words['ok']*100/max(wn,1):.1f}%",
        f"- 재번역 필요(stale): {tot['stale']} / 미번역(missing): {tot['missing']}"
        f" / 영문 잔존(untranslated): {tot['untranslated']}",
        "",
        "| 파일 | 항목 | ok | stale | missing | 영문잔존 | 고아 | 미완료 단어 |",
        "|---|---:|---:|---:|---:|---:|---:|---:|",
    ]
    for rel, cnt, c, w, orph in sorted(per_file, key=lambda x: x[0]):
        todo = w["stale"] + w["missing"] + w["untranslated"]
        lines.append(f"| {rel} | {cnt} | {c['ok']} | {c['stale']} | "
                     f"{c['missing']} | {c['untranslated']} | {orph} | {todo:,} |")
    lines.append("")
    path.write_text("\n".join(lines), encoding="utf-8")


def write_worklists(result, outdir: Path):
    """One plain list of keys to (re)translate per file, for translators."""
    outdir.mkdir(parents=True, exist_ok=True)
    for old in outdir.glob("*.txt"):
        old.unlink()
    for rel, d in result.items():
        todo = [r for r in d["rows"]
                if r["status"] in ("stale", "missing", "untranslated")]
        if not todo and not d["orphans"]:
            continue
        name = rel.replace("/", "__")
        with open(outdir / name, "w", encoding="utf-8") as f:
            for r in todo:
                f.write(f"{r['status']}\t{r['key']}\n")
            for o in d["orphans"]:
                f.write(f"orphan\t{o}\n")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--json")
    ap.add_argument("--md")
    ap.add_argument("--worklist")
    a = ap.parse_args()
    res = analyse()
    if a.json:
        Path(a.json).write_text(json.dumps(res, ensure_ascii=False, indent=1),
                                encoding="utf-8")
    if a.md:
        write_md(res, Path(a.md))
    if a.worklist:
        write_worklists(res, Path(a.worklist))
    tot, words, _ = summarise(res)
    n = sum(tot.values())
    print(f"entries={n} ok={tot['ok']} stale={tot['stale']} "
          f"missing={tot['missing']} untranslated={tot['untranslated']} "
          f"word_coverage={words['ok']*100/max(sum(words.values()),1):.1f}%")


if __name__ == "__main__":
    main()
