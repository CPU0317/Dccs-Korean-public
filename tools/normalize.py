#!/usr/bin/env python3
"""Normalise translations/ko/** against the 0.35.0 English reference.

* re-orders entries to follow the English file order (diff-friendly)
* moves entries whose key no longer exists upstream to
  translations/ko/_orphans/<section>/<file> (kept for reuse when an item was
  merely renamed – never loaded by the game)
* preserves '#ko-verified:' markers and the file header

Idempotent: running it twice changes nothing.
"""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from dcss_db import parse_file  # noqa: E402
from coverage import verified_keys, VERIFIED_MARK  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
EN = ROOT / "reference" / "en"
KO = ROOT / "translations" / "ko"
ORPH = KO / "_orphans"


def render(header, entries, verified):
    out = list(header)
    for e in entries:
        out.append("%%%%")
        if e.lookup in verified:
            out.append(f"{VERIFIED_MARK} 0.35.0")
        out.append(e.key)
        out.append("")
        out.append(e.value[:-1] if e.value.endswith("\n") else e.value)
    out.append("%%%%")
    return "\n".join(out) + "\n"


def main() -> int:
    changed = 0
    for sec in ("descript", "database", "strings"):
        for ko_path in sorted((KO / sec).glob("*.txt")):
            en_path = EN / sec / ko_path.name
            if not en_path.exists():
                print(f"warning: {ko_path} has no English counterpart")
                continue
            en = parse_file(en_path)
            ko = parse_file(ko_path)
            ver = verified_keys(ko_path)
            keep = [ko.entries[k] for k in en.entries if k in ko.entries]
            orphans = [e for k, e in ko.entries.items() if k not in en.entries]
            new = render(ko.header, keep, ver)
            if new != ko_path.read_text(encoding="utf-8"):
                ko_path.write_text(new, encoding="utf-8")
                changed += 1
            if orphans:
                op = ORPH / sec / ko_path.name
                op.parent.mkdir(parents=True, exist_ok=True)
                prev = parse_file(op) if op.exists() else None
                merged = list(prev.entries.values()) if prev else []
                seen = {e.lookup for e in merged}
                merged += [e for e in orphans if e.lookup not in seen]
                op.write_text(render(["# 0.35.0에 존재하지 않는 키 (참고용, 게임에서 로드되지 않음)"],
                                     merged, set()), encoding="utf-8")
                print(f"{sec}/{ko_path.name}: {len(orphans)} orphan(s) archived")
    print(f"normalised {changed} file(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
