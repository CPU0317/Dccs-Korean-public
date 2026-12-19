#!/usr/bin/env python3
"""Merge 'key<TAB>Korean' lines into a translation catalog.

    tools/apply_tsv.py strings/nouns-monsters.txt batch.tsv [more.tsv ...]
    tools/apply_tsv.py descript/monsters.txt batch.txt      (%%%% format input)

Input files ending in .txt are read in the game's own '%%%%' catalog
format (key line, blank line, multi-line value); others as TSV.

* the target is translations/ko/<section>/<file>; the English reference is
  reference/en/<section>/<file>
* every key must exist in the reference (case-insensitive for nouns);
  unknown keys are an error, so typos are caught
* existing translations are kept unless the TSV gives a new value
* written entries get '#ko-verified: 0.35.0' and follow reference order
* values may use '\\n' for line breaks
"""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from dcss_db import parse_file  # noqa: E402
from coverage import verified_keys, VERIFIED_MARK  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        return 2
    rel = sys.argv[1]
    ref = parse_file(ROOT / "reference" / "en" / rel)
    target = ROOT / "translations" / "ko" / rel
    cur = parse_file(target) if target.exists() else None
    values = {k: e.value.rstrip("\n") for k, e in (cur.entries.items() if cur else [])}
    verified = verified_keys(target)
    errors = 0
    added = 0
    for tsv in sys.argv[2:]:
        if tsv.endswith(".txt"):
            src = parse_file(Path(tsv))
            for k, e in src.entries.items():
                if k not in ref.entries:
                    print(f"{tsv}:{e.lineno}: key not in reference: {e.key!r}")
                    errors += 1
                    continue
                val = e.value.rstrip("\n")
                if not val.strip():
                    print(f"{tsv}:{e.lineno}: empty value for {e.key!r}")
                    errors += 1
                    continue
                values[k] = val
                verified.add(k)
                added += 1
            continue
        for n, line in enumerate(Path(tsv).read_text(encoding="utf-8").splitlines(), 1):
            if not line.strip() or line.startswith("#"):
                continue
            if "\t" not in line:
                print(f"{tsv}:{n}: no TAB: {line!r}")
                errors += 1
                continue
            key, val = line.split("\t", 1)
            k = key.strip().lower()
            if k not in ref.entries:
                print(f"{tsv}:{n}: key not in reference: {key!r}")
                errors += 1
                continue
            val = val.strip().replace("\\n", "\n")
            if not val:
                print(f"{tsv}:{n}: empty value for {key!r}")
                errors += 1
                continue
            values[k] = val
            verified.add(k)
            added += 1
    if errors:
        print(f"{errors} error(s); nothing written")
        return 1
    out = [f"# DCSS 0.35.0 한국어 번역 — 원문: reference/en/{rel}"]
    for k, e in ref.entries.items():
        if k not in values:
            continue
        out.append("%%%%")
        if k in verified:
            out.append(f"{VERIFIED_MARK} 0.35.0")
        out.append(e.key)
        out.append("")
        out.append(values[k])
    out.append("%%%%")
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text("\n".join(out) + "\n", encoding="utf-8")
    print(f"{rel}: {added} value(s) applied, {len(values)}/{len(ref.entries)} translated")
    return 0


if __name__ == "__main__":
    sys.exit(main())
