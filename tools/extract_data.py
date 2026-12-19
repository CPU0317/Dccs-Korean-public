#!/usr/bin/env python3
"""Extract player-visible sentences from DCSS data headers.

    tools/extract_data.py <crawl-ref/source> [--out reference/en/strings]

tools/extract_messages.py only reads *.cc files, so text that lives in data
tables (mutation-data.h: what the 'A' screen shows and the gain/lose
messages; duration-data.h: '@' descriptions and expiry messages;
bane-data.h, sacrifice-data.h, branch-data.h, xp-evoker-data.h) and message
calls inside headers never became catalog keys.  This tool takes every
string literal (adjacent literals joined) from those headers that reads like
a sentence or phrase and writes the ones no other reference file already
has to reference/en/strings/shared-data.txt (shared- prefix: the text is
shown both as messages and on the 'A'/'@' screens, so it loads into both
engine catalogs).  printf conversions become
{0}, {1}, ... exactly as in extract_messages.py.
"""
from __future__ import annotations

import argparse
import re
import sys
from collections import OrderedDict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from extract_messages import read_literal_seq, strip_comments, useful  # noqa: E402

# Only plain conversions: data-table text such as "(+50% incoming damage)"
# is not a format string, and "% i" must stay as written.
CONV = re.compile(r"%%|%[-+#0]*[0-9]*(?:\.[0-9]+)?(?:l|ll|z)?[sdiufc]")


def to_key(fmt: str) -> str:
    idx = 0

    def repl(m):
        nonlocal idx
        if m.group(0) == "%%":
            return "%"
        idx += 1
        return "{%d}" % (idx - 1)
    return CONV.sub(repl, fmt)

HEADERS = ["mutation-data.h", "duration-data.h", "bane-data.h",
           "sacrifice-data.h", "branch-data.h", "xp-evoker-data.h",
           "art-func.h", "delay.h"]

# literal must contain a word, a space and another word
PHRASE = re.compile(r"[A-Za-z]{2,}[^ ]* +\S")


def literals(text: str):
    i, n = 0, len(text)
    while i < n:
        if text[i] == '"':
            line = text.count("\n", 0, i) + 1
            s, j = read_literal_seq(text, i)
            # skip #include "..." and string arguments to tile/prop keys
            ls = text.rfind("\n", 0, i) + 1
            if not text[ls:i].lstrip().startswith("#"):
                yield s, line
            i = j
        elif text[i] == "'" and i + 2 < n:
            j = i + 1
            while j < n and text[j] != "'":
                j += 2 if text[j] == "\\" else 1
            i = j + 1
        else:
            i += 1


# .cc files whose sentences are developer diagnostics, map/vault compiler
# errors, Lua binding errors or arena/test tooling: never seen in play.
CC_SKIP = re.compile(r"^(wiz-|dbg-|ctest|fuzz|test|l-|arena|mapdef|crash|"
                     r"initfile|files|dlua|clua|database|tags|syscalls|"
                     r"stringutil|unicode|tilepick|tilereg|tilesdl|"
                     r"windowmanager|webtiles|json|sqldbm|libutil|"
                     r"maps|dgn-|util|dungeon|tileweb|wizard|mon-pick|mapmark)")
# sentence-shaped literal: capital start, a space-separated word, end mark
SENTENCE = re.compile(r"^[A-Z][^\n]* [a-z][^\n]*[.!?]$")
DEBUG = re.compile(r"(?i)\b(bug|buggy|debug|invalid|unknown|failed to|"
                   r"failure|can't find|cannot find|expected|error:|assert|"
                   r"mismatch|out of bounds|vault|bookkeeping|book-keeping|"
                   r"save file|savefile|marshall|unmarshall|tag |props)\b")


def cc_sentences(src: Path, have: set):
    """Sentence literals in *.cc that are not message-call arguments
    (tables, ternaries, variables) and that no catalog has yet."""
    found: "OrderedDict[str, list[str]]" = OrderedDict()
    for f in sorted(src.glob("*.cc")):
        if CC_SKIP.match(f.name):
            continue
        text = strip_comments(f.read_text(encoding="utf-8", errors="replace"))
        for s, line in literals(text):
            key = to_key(s).strip()
            if not SENTENCE.match(key) or DEBUG.search(key) or key in have \
                    or key.lower() in have or not useful(key):
                continue
            found.setdefault(key, []).append(f"{f.name}:{line}")
    return found


def art_fields(src: Path):
    """Yield (field, value, line) for every string field of art-data.txt,
    joined the way util/art-data.pl joins them: a continuation line starting
    with '+' begins a new display line, any other continuation adds a
    space."""
    p = src / "art-data.txt"
    if not p.exists():
        return
    field, value, start = None, "", 0
    for n, raw in enumerate(p.read_text(encoding="utf-8").split("\n"), 1):
        line = raw.rstrip()
        if line.startswith("#"):
            continue
        if line[:1] in (" ", "\t", "+") and field:
            sep = "\n" if line.startswith("+") else " "
            value += sep + re.sub(r"^(\+|\s*)", "", line)
            continue
        if field:
            yield field, value, start
            field = None
        m = re.match(r"([^:]+):\s*(.*)", line)
        if m:
            field, value, start = m.group(1).strip(), m.group(2).strip(), n
    if field:
        yield field, value, start


def existing_keys(ref: Path, skip) -> set:
    keys = set()
    for f in ref.glob("*.txt"):
        if f.name in skip:
            continue
        for blk in f.read_text(encoding="utf-8").split("%%%%"):
            ls = [l for l in blk.strip("\n").split("\n") if not l.startswith("#")]
            if "" in ls:
                k = "\n".join(ls[:ls.index("")])
                keys.add(k)
                keys.add(k.lower())
    return keys


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("source")
    ap.add_argument("--out", default=str(Path(__file__).resolve().parent.parent
                                         / "reference" / "en" / "strings"))
    a = ap.parse_args()
    src = Path(a.source)
    out = Path(a.out)
    name = "shared-data.txt"
    have = existing_keys(out, {name, "shared-source.txt"})
    found: "OrderedDict[str, list[str]]" = OrderedDict()
    for h in HEADERS:
        p = src / h
        if not p.exists():
            continue
        text = strip_comments(p.read_text(encoding="utf-8", errors="replace"))
        for s, line in literals(text):
            if not PHRASE.search(s) or "_" in s and " " not in s:
                continue
            key = to_key(s).strip()
            if "\n" in key or not useful(key) or key in have:
                continue
            # duration name_text entries are wizard-mode labels
            if h == "duration-data.h" and key[0].islower() \
                    and not re.search(r"[.!?)]$", key):
                continue
            found.setdefault(key, []).append(f"{h}:{line}")
    # unrandart brand/extra lines ("Sonic Wave: It radiates ..."), shown
    # one display line at a time by describe.cc _format_dbrand()
    for field, value, line in art_fields(src):
        if field not in ("DBRAND", "DESCRIP"):
            continue
        for part in value.split("\n"):
            key = part.strip()
            if key and useful(key) and key not in have:
                found.setdefault(key, []).append(f"art-data.txt:{line}")
    write(out / name, found, "데이터 헤더")
    print(f"{len(found)} keys -> {out / name}")
    # descriptions and database text count as "already translated" too
    for sec in ("descript", "database"):
        for f in (out.parent / sec).glob("*.txt"):
            for blk in f.read_text(encoding="utf-8").split("%%%%"):
                have.add(blk.strip())
    have.update(found)
    cc = cc_sentences(src, have)
    write(out / "shared-source.txt", cc, "C++ 소스의 표·변수 문장")
    print(f"{len(cc)} keys -> {out / 'shared-source.txt'}")


def write(path: Path, found, what: str):
    lines = [f"# 자동 생성: tools/extract_data.py (DCSS 0.35.0 {what})",
             "# 값(value)은 영문 원문. 번역은 translations/ko/strings/ 의 같은 파일에 작성."]
    for key, locs in found.items():
        lines += ["%%%%", "# src: " + ", ".join(locs[:3]) + (" ..." if len(locs) > 3 else ""),
                  key, "", key]
    lines.append("%%%%")
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
