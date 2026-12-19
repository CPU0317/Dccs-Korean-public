#!/usr/bin/env python3
"""CI gate for translations/ko/**.

Errors (fail CI):
  E1 file is not valid UTF-8 / has CR line endings / BOM
  E2 duplicate key inside one file
  E3 key not present in the 0.35.0 English file (orphan in live data)
  E4 machine tokens differ from English (@foo@, %s, <colour>, {{lua}}, $var)
  E5 empty translation for a non-empty English entry
  E6 file name not present upstream (would never be loaded)
Warnings:
  W4 like E4, but in a legacy entry not yet re-translated for 0.35.0
  W1 entry still looks English (hangul ratio < 0.5)
  W2 glossary violation (term in GLOSSARY 'forbidden' column used)
"""
from __future__ import annotations

import re
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from dcss_db import parse_file, tokens, hangul_ratio  # noqa: E402
from coverage import verified_keys  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
EN = ROOT / "reference" / "en"
KO = ROOT / "translations" / "ko"
GLOSSARY = ROOT / "docs" / "GLOSSARY.md"

# Some upstream entries legitimately drop or reorder tokens when the
# sentence is restructured; list "<section>/<file>:<key>" here to waive E4.
TOKEN_WAIVERS = ROOT / "tools" / "token_waivers.txt"
# Speech-database slots that Korean sentences may leave out: English
# pronouns and the " to <foe>" / " at <foe>" phrases (see AGENTS.md 4.2).
DROPPABLE_DB_TOKENS = {
    "@to_foe@", "@at_foe@", "@possessive@", "@Possessive@", "@subjective@",
    "@Subjective@", "@objective@", "@reflexive@", "@pronoun@", "@foe,@",
    "@a_foe@", "@hands@", "@hand@", "@hand_conj@", "@at_foe/around@", "@feet@", "@foot@",
    "@head@", "@at@", "@arms@", "@skin@",
}


def load_forbidden():
    """Parse rows of tables headed '| English | 한국어 | 금지 표현 | ... |'."""
    rules = []
    if not GLOSSARY.exists():
        return rules
    in_table = False
    for line in GLOSSARY.read_text(encoding="utf-8").splitlines():
        if not line.strip().startswith("|"):
            in_table = False
            continue
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if cells[:3] == ["English", "한국어", "금지 표현"]:
            in_table = True
            continue
        if not in_table or len(cells) < 3 or set(cells[0]) <= set("-: "):
            continue
        for bad in re.split(r"[,/]", cells[2]):
            bad = bad.strip().strip("`")
            if bad and bad != "-":
                # must start a word: "볼트" must not match inside "코볼트"
                rules.append((cells[0], cells[1], re.compile(r"(?<![가-힣])" + re.escape(bad))))
    return rules


def main() -> int:
    errors, warnings = [], []
    waivers = set()
    if TOKEN_WAIVERS.exists():
        waivers = {l.strip() for l in TOKEN_WAIVERS.read_text().splitlines()
                   if l.strip() and not l.startswith("#")}
    forbidden = load_forbidden()

    for sec in ("descript", "database", "strings"):
        for ko_path in sorted((KO / sec).glob("*.txt")):
            rel = f"{sec}/{ko_path.name}"
            raw = ko_path.read_bytes()
            try:
                text = raw.decode("utf-8")
            except UnicodeDecodeError as ex:
                errors.append(f"E1 {rel}: not UTF-8 ({ex})")
                continue
            if raw.startswith(b"\xef\xbb\xbf"):
                errors.append(f"E1 {rel}: UTF-8 BOM")
            if b"\r" in raw:
                errors.append(f"E1 {rel}: CR line endings")
            en_path = EN / sec / ko_path.name
            if not en_path.exists():
                errors.append(f"E6 {rel}: no such upstream file")
                continue
            en = parse_file(en_path)
            ko = parse_file(ko_path)
            verified = verified_keys(ko_path)
            keys = Counter()
            for line_key in [e.lookup for e in ko.duplicates]:
                keys[line_key] += 1
            for k in keys:
                errors.append(f"E2 {rel}: duplicate key '{k}'")
            for k, e in ko.entries.items():
                where = f"{rel}:{e.lineno} [{e.key}]"
                if k not in en.entries:
                    errors.append(f"E3 {where}: key not in 0.35.0 (run tools/normalize.py)")
                    continue
                src = en.entries[k].value
                if src.strip() and not e.value.strip():
                    errors.append(f"E5 {where}: empty translation")
                    continue
                a, b = Counter(tokens(src)), Counter(tokens(e.value))
                if rel.startswith("database/"):
                    # Korean has no capitalised article, so @The_x@ and
                    # @the_x@ resolve to the same text: compare them as one.
                    a = Counter(t[0] + t[1].lower() + t[2:] if t.startswith("@The_") else t
                                for t in a.elements())
                    b = Counter(t[0] + t[1].lower() + t[2:] if t.startswith("@The_") else t
                                for t in b.elements())
                    # Korean drops English pronouns and "to/at <foe>" slots.
                    for t in DROPPABLE_DB_TOKENS:
                        if b[t] < a[t]:
                            a[t] = b[t]
                if a != b and f"{rel}:{k}" not in waivers:
                    miss = sorted((a - b).elements())
                    extra = sorted((b - a).elements())
                    msg = f"{where}: tokens differ missing={miss} extra={extra}"
                    # Strict for entries re-translated for 0.35.0; legacy
                    # (2014) entries are already reported as stale.
                    if k in verified:
                        errors.append("E4 " + msg)
                    else:
                        warnings.append("W4 " + msg)
                if hangul_ratio(e.value) < 0.5 and src.strip():
                    warnings.append(f"W1 {where}: looks untranslated")
                for en_term, ko_term, bad in forbidden:
                    m = bad.search(e.value)
                    if m:
                        warnings.append(f"W2 {where}: '{m.group(0)}' -> use '{ko_term}' ({en_term})")

    for w in warnings:
        print("warning:", w)
    for e in errors:
        print("error:", e)
    print(f"{len(errors)} error(s), {len(warnings)} warning(s)")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
