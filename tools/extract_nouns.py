#!/usr/bin/env python3
"""Extract display nouns (monsters, items, terrain, spells, gods) from the
original 0.35.0 source into reference/en/strings/nouns-<category>.txt.

    tools/extract_nouns.py [upstream/stone_soup-0.35.0/source]

These are the words that fill {N} slots in message patterns ("You hit
{0}." with {0} = "the orc"). The engine looks fragments up case-
insensitively after dropping a leading article, so keys are the bare
singular noun in lower case. Translators copy entries into
translations/ko/strings/<same file> with a Korean value.
"""
from __future__ import annotations

import re
import sys
from collections import OrderedDict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "upstream" / "stone_soup-0.35.0" / "source"
OUT = ROOT / "reference" / "en" / "strings"


def drop_tag34(text: str) -> str:
    """Remove '#if TAG_MAJOR_VERSION == 34' blocks (removed content kept only
    for old saves). Keeps an '#else' branch if present."""
    out, stack = [], []   # stack of 'skip'/'keep'
    for line in text.split("\n"):
        s = line.strip()
        if s.startswith("#if"):
            stack.append("skip" if "TAG_MAJOR_VERSION == 34" in s else "keep")
            if stack[-1] == "keep":
                out.append(line)
            continue
        if s.startswith("#else") and stack:
            stack[-1] = {"skip": "else-keep", "keep": "keep"}.get(stack[-1], stack[-1])
            continue
        if s.startswith("#endif") and stack:
            stack.pop()
            continue
        if any(x == "skip" for x in stack):
            continue
        out.append(line)
    return "\n".join(out)


def func_body(text: str, signature: str) -> str:
    i = text.index(signature)
    j = text.index("{", i)
    depth = 0
    for k in range(j, len(text)):
        if text[k] == "{":
            depth += 1
        elif text[k] == "}":
            depth -= 1
            if depth == 0:
                return text[j:k]
    return text[j:]


CASE_RETURN = re.compile(r'case\s+([A-Z0-9_]+)\s*:\s*return\s+"([^"]+)"')


def add(d, name, note):
    name = name.strip()
    if not name or name.startswith("removed ") or "buggy" in name.lower():
        return
    key = name.lower()
    for art in ("the ", "a ", "an "):
        if key.startswith(art):
            key = key[len(art):]
    d.setdefault(key, (name, note))


def monsters():
    d = OrderedDict()
    for y in sorted((SRC / "dat" / "mons").glob("*.yaml")):
        if y.name.startswith("TEST"):
            continue
        m = re.search(r'^name:\s*"?([^"\n]+?)"?\s*$', y.read_text(encoding="utf-8"), re.M)
        if m:
            add(d, m.group(1), f"dat/mons/{y.name}")
    return d


def items():
    d = OrderedDict()
    prop = drop_tag34((SRC / "item-prop.cc").read_text(encoding="utf-8"))
    for kind, note in (("WPN", "weapon"), ("ARM", "armour"), ("MI", "missile")):
        for m in re.finditer(r'\{\s*%s_[A-Z0-9_]+,\s*"([^"]+)"' % kind, prop):
            add(d, m.group(1), note)
    name = drop_tag34((SRC / "item-name.cc").read_text(encoding="utf-8"))
    for sig, fmt in (("const char* potion_type_name(int potiontype)", "potion of {}"),
                     ("const char* scroll_type_name(int scrolltype)", "scroll of {}"),
                     ("static const char* _wand_type_name(int wandtype)", "wand of {}"),
                     ("static string misc_type_name(int type)", "{}"),
                     ("static const char* _book_type_name(int booktype)", "{}")):
        for _, n in CASE_RETURN.findall(func_body(name, sig)):
            add(d, fmt.format(n), sig.split("(")[0].split()[-1])
    for enum, n in CASE_RETURN.findall(func_body(name, "const char* jewellery_effect_name(int jeweltype, bool terse)")):
        cls = "ring" if enum.startswith("RING_") else "amulet" if enum.startswith("AMU_") else None
        if cls:
            add(d, f"{cls} of {n}", "jewellery")
    return d


def features():
    d = OrderedDict()
    text = drop_tag34((SRC / "feature-data.h").read_text(encoding="utf-8"))
    for m in re.finditer(r'DNGN_[A-Za-z0-9_#]+,\s*"([^"]+)"', text):
        add(d, m.group(1), "feature-data.h")
    return d


def spells():
    d = OrderedDict()
    text = drop_tag34((SRC / "spl-data.h").read_text(encoding="utf-8"))
    for m in re.finditer(r'\{\s*SPELL_[A-Z0-9_]+,\s*"([^"]+)"', text):
        add(d, m.group(1), "spl-data.h")
    return d


def skills():
    d = OrderedDict()
    text = drop_tag34((SRC / "skills.cc").read_text(encoding="utf-8"))
    body = text[text.index("skill_titles[NUM_SKILLS][7]"):]
    body = body[:body.index("};")]
    for m in re.finditer(r'^\s*\{"([^"]+)",', body, re.M):
        add(d, m.group(1), "skills.cc skill_titles")
    return d


def _yaml_names(sub):
    d = OrderedDict()
    for f in sorted((SRC / "dat" / sub).glob("*.yaml")):
        if f.name.startswith("deprecated-"):
            continue
        m = re.search(r'^name:\s*"?([^"\n]+)"?\s*$', f.read_text(encoding="utf-8"), re.M)
        if m:
            add(d, m.group(1).strip(), f"dat/{sub}/{f.name}")
    return d


def species():
    return _yaml_names("species")


def backgrounds():
    return _yaml_names("jobs")


def gods():
    d = OrderedDict()
    text = drop_tag34((SRC / "religion.cc").read_text(encoding="utf-8"))
    body = func_body(text, "string god_name(god_type which_god, bool long_name)")
    for _, n in CASE_RETURN.findall(body):
        add(d, n, "god_name")
    return d


def write(name, d):
    lines = ["# 자동 생성: tools/extract_nouns.py (DCSS 0.35.0 원본 소스)",
             "# 키 = 관사 없는 영문 소문자 명사. 번역은 translations/ko/strings/ 의 같은 파일에 작성."]
    for key, (orig, note) in d.items():
        lines += ["%%%%", f"# {note}", key, "", orig]
    lines.append("%%%%")
    (OUT / name).write_text("\n".join(lines) + "\n", encoding="utf-8")
    return len(d)


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    seen = set()
    total = 0
    for name, fn in (("nouns-monsters.txt", monsters), ("nouns-items.txt", items),
                     ("nouns-features.txt", features), ("nouns-spells.txt", spells),
                     ("nouns-gods.txt", gods), ("nouns-skills.txt", skills),
                     ("nouns-species.txt", species), ("nouns-backgrounds.txt", backgrounds)):
        d = OrderedDict((k, v) for k, v in fn().items() if k not in seen)
        seen.update(d)
        n = write(name, d)
        total += n
        print(f"{name}: {n}")
    print(f"total {total}")


if __name__ == "__main__":
    main()
