#!/usr/bin/env python3
"""Extract message format strings from the DCSS C++ source into catalog keys.

    tools/extract_messages.py <crawl-ref/source> [--out reference/en/strings]

For every call to a message function the first string-literal argument
(after any channel/param arguments) is taken, adjacent literals are joined,
printf conversions become {0}, {1}, ... and the result is written to
reference/en/strings/messages-<topic>.txt in catalog format:

    %%%%
    # src: fight.cc:123
    You hit {0}.

    You hit {0}.
    %%%%

The value is the English text itself; translators copy the entry into
translations/ko/strings/<same file> and replace the value with Korean.
"""
from __future__ import annotations

import argparse
import re
from collections import OrderedDict, defaultdict
from pathlib import Path

# function -> (max args to skip before the format, prefix placeholder?)
FUNCS = {
    "mpr": (1, False),
    "mprf": (2, False),
    "mprf_nocap": (2, False),
    "mpr_nojoin": (1, False),
    "mprf_nojoin": (1, False),
    "simple_monster_message": (1, True),   # "<monster name>" + text
    "simple_god_message": (0, True),       # "<god name>" + text
    "god_speaks": (1, False),
}
CALL = re.compile(r"\b(" + "|".join(FUNCS) + r")\s*\(")
PRINTF = re.compile(r"%(?:\d+\$)?[-+ #0]*(?:\d+|\*)?(?:\.(?:\d+|\*))?(?:hh|h|ll|l|z|j|t|L)?([diouxXeEfgGcsp%])")

TOPICS = [
    ("combat", r"^(attack|melee-attack|ranged-attack|fight|throw|mon-death|ouch|spl-damage|beam)\b"),
    ("religion", r"^(god-|religion|sacrifice)"),
    ("spells", r"^(spl-|spell|evoke|cloud|zap|mon-spell|mon-cast)"),
    ("monsters", r"^(mon-|monster|ghost|dactions|shout|attitude-change|behold)"),
    ("items", r"^(item|invent|wield|potion|scroll|food|artefact|shopping|decks|acquire|evoke|equipment|unrand|makeitem|pickup)"),
    ("travel", r"^(travel|stairs|branch|dungeon|level-state|view|viewmap|exclude|map-|terrain|traps|teleport|movement|abyss|zot)"),
    ("player", r"^(player|mutation|transform|skills|xp|ability|status|timed-effects|hiscores|ouch|rest|delay|religion|tag|pcallbacks|duration)"),
    ("ui", r"^(menu|hints|tutorial|command|macro|startup|newgame|ui|output|describe|lookup|message|main|files|initfile|options|prompt|quiver|playable|chardump|notes|directn|targ-|tilereg)"),
]
SKIP_FILES = re.compile(r"^(wiz-|dbg-|test|fake|debug|arena|scorefile)")


def topic_for(filename: str) -> str:
    for name, pat in TOPICS:
        if re.search(pat, filename):
            return name
    return ""


def read_literal_seq(src: str, i: int):
    """Read adjacent C string literals starting at src[i] == '"'."""
    out = []
    n = len(src)
    while i < n and src[i] == '"':
        j = i + 1
        buf = []
        while j < n and src[j] != '"':
            if src[j] == "\\" and j + 1 < n:
                esc = src[j + 1]
                buf.append({"n": "\n", "t": "\t", '"': '"', "\\": "\\", "'": "'"}.get(esc, "\\" + esc))
                j += 2
                continue
            buf.append(src[j])
            j += 1
        out.append("".join(buf))
        i = j + 1
        while i < n and src[i] in " \t\r\n":
            i += 1
    return "".join(out), i


def first_format(src: str, start: int, skip_max: int):
    """Find the format literal among the first skip_max+1 arguments."""
    i, depth, arg = start, 0, 0
    n = len(src)
    while i < n:
        c = src[i]
        if c in " \t\r\n":
            i += 1
            continue
        if c == '"' and depth == 0:
            text, end = read_literal_seq(src, i)
            if end < n and src[end] in ",)":
                return text
            return None   # literal is part of an expression (e.g. "a" + b)
        if c in "([{":
            depth += 1
        elif c in ")]}":
            if depth == 0:
                return None
            depth -= 1
        elif c == "," and depth == 0:
            arg += 1
            if arg > skip_max:
                return None
        elif c == '"':
            _, i = read_literal_seq(src, i)
            continue
        elif c == "'":
            i = src.find("'", i + 2) + 1 if src[i + 1] != "\\" else src.find("'", i + 3) + 1
            continue
        i += 1
    return None


def to_key(fmt: str, prefix: bool):
    idx = 0

    def repl(m):
        nonlocal idx
        if m.group(1) == "%":
            return "%"
        idx += 1
        return "{%d}" % (idx - 1 + (1 if prefix else 0))

    body = PRINTF.sub(repl, fmt)
    if prefix:
        body = "{0}" + body
    return body


def strip_comments(src: str) -> str:
    # remove /* */ and // comments without touching string literals
    out, i, n = [], 0, len(src)
    while i < n:
        c = src[i]
        if c == '"':
            j = i + 1
            while j < n and src[j] != '"':
                j += 2 if src[j] == "\\" else 1
            out.append(src[i:j + 1])
            i = j + 1
        elif c == "'" and i + 2 < n:
            j = i + 1
            while j < n and src[j] != "'":
                j += 2 if src[j] == "\\" else 1
            out.append(src[i:j + 1])
            i = j + 1
        elif src.startswith("//", i):
            j = src.find("\n", i)
            i = n if j < 0 else j
        elif src.startswith("/*", i):
            j = src.find("*/", i + 2)
            seg = src[i:(n if j < 0 else j + 2)]
            out.append("\n" * seg.count("\n"))
            i = n if j < 0 else j + 2
        else:
            out.append(c)
            i += 1
    return "".join(out)


def useful(key: str) -> bool:
    letters = re.sub(r"\{\d+\}|<[^>]*>", "", key)
    return len(re.findall(r"[A-Za-z]", letters)) >= 3


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("source")
    ap.add_argument("--out", default=str(Path(__file__).resolve().parent.parent
                                         / "reference" / "en" / "strings"))
    a = ap.parse_args()
    src_dir = Path(a.source)
    found: dict[str, "OrderedDict[str, list[str]]"] = defaultdict(OrderedDict)
    for f in sorted(src_dir.glob("*.cc")):
        if SKIP_FILES.match(f.name):
            continue
        text = strip_comments(f.read_text(encoding="utf-8", errors="replace"))
        # Skip wizard/debug-only blocks crudely: lines inside #ifdef WIZARD
        for m in CALL.finditer(text):
            fn = m.group(1)
            skip, prefix = FUNCS[fn]
            fmt = first_format(text, m.end(), skip)
            if fmt is None:
                continue
            key = to_key(fmt, prefix).strip()
            if "\n" in key or not useful(key):
                continue
            line = text.count("\n", 0, m.start()) + 1
            topic = topic_for(f.name)
            name = f"messages-{topic}.txt" if topic else "messages.txt"
            found[name].setdefault(key, []).append(f"{f.name}:{line}")

    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    # a key appears in exactly one file (first topic that saw it)
    seen = set()
    total = 0
    for name in sorted(found):
        lines = ["# 자동 생성: tools/extract_messages.py (DCSS 0.35.0 C++ 소스)",
                 "# 값(value)은 영문 원문. 번역은 translations/ko/strings/ 의 같은 파일에 작성."]
        for key, locs in found[name].items():
            if key in seen:
                continue
            seen.add(key)
            lines.append("%%%%")
            lines.append("# src: " + ", ".join(locs[:3]) + (" ..." if len(locs) > 3 else ""))
            lines.append(key)
            lines.append("")
            lines.append(key)
            total += 1
        lines.append("%%%%")
        (out / name).write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"{total} unique message keys in {len(found)} files -> {out}")


if __name__ == "__main__":
    main()
