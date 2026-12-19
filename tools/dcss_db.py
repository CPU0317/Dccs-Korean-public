"""DCSS text database (.txt) parser / writer.

Mirrors crawl-ref/source/database.cc::_parse_text_db exactly:
  * lines starting with '#' are skipped everywhere (even inside entries)
  * '%%%%' starts a new entry; the first following line is the key
  * keys are trimmed and lowercased for lookup
  * value lines are right-trimmed; leading blank lines of a value are dropped
"""
from __future__ import annotations

import re
from collections import OrderedDict
from dataclasses import dataclass, field
from pathlib import Path


@dataclass
class Entry:
    key: str            # key as written in the file (original case)
    value: str          # value as the engine stores it
    lineno: int = 0

    @property
    def lookup(self) -> str:
        return self.key.strip().lower()


@dataclass
class TextDB:
    path: Path | None
    header: list[str] = field(default_factory=list)   # comment/preamble lines
    entries: "OrderedDict[str, Entry]" = field(default_factory=OrderedDict)
    duplicates: list[Entry] = field(default_factory=list)


def parse_text(text: str, path: Path | None = None) -> TextDB:
    db = TextDB(path)
    key = None
    key_line = 0
    value: list[str] = []
    in_entry = False

    def flush():
        if key:
            v = "".join(value).lstrip("\n")
            e = Entry(key.strip(), v, key_line)
            if e.lookup in db.entries:
                db.duplicates.append(db.entries[e.lookup])
            db.entries[e.lookup] = e   # engine: DBM_REPLACE -> last wins

    lines = text.split("\n")
    if lines and lines[-1] == "":
        lines.pop()          # LineInput does not yield a line after the final newline
    for n, raw in enumerate(lines, 1):
        line = raw.rstrip("\r")
        if line.startswith("#"):
            if not in_entry:
                db.header.append(line)
            continue
        if line.startswith("%%%%"):
            flush()
            key, value, in_entry = None, [], True
            continue
        if not in_entry:
            if line.strip():
                db.header.append(line)
            continue
        if key is None:
            key, key_line = line, n
        else:
            value.append(line.rstrip() + "\n")
    flush()
    return db


def parse_file(path: Path) -> TextDB:
    return parse_text(Path(path).read_text(encoding="utf-8"), Path(path))


def write_db(db: TextDB, path: Path) -> None:
    out: list[str] = []
    out.extend(db.header)
    for e in db.entries.values():
        out.append("%%%%")
        out.append(e.key)
        out.append("")
        out.append(e.value[:-1] if e.value.endswith("\n") else e.value)
    out.append("%%%%")
    Path(path).write_text("\n".join(out) + "\n", encoding="utf-8")


# ---------------------------------------------------------------------------
# Placeholder / markup extraction used for validation.
# A translation must keep every machine-readable token of the source.
TOKEN_PATTERNS = [
    re.compile(r"@[A-Za-z_][A-Za-z0-9_]*@"),        # @The_monster@, @player_god@
    re.compile(r"%[-+ #0]*\d*(?:\.\d+)?[sdiuxXfc%]"),  # printf
    re.compile(r"<\/?[a-zA-Z]+>"),                   # <lightred> colour tags
    re.compile(r"\{\{.*?\}\}", re.S),               # {{ lua }}
    re.compile(r"\$[A-Za-z_]+\$?"),                  # $foo variables
    re.compile(r"\{\d+(?::[^{}\s]*)?\}"),             # {0} / {0:을} catalog holes
]
HOLE = re.compile(r"\{(\d+)(?::[^{}\s]*)?\}")


LUA_BLOCK = re.compile(r"\{\{.*?\}\}", re.S)


def tokens(text: str) -> list[str]:
    """Machine tokens that must survive translation.

    Lua blocks contain translatable string literals, so a block counts as a
    single opaque '{{lua}}' token; tokens inside it are not compared.
    """
    found: list[str] = ["{{lua}}"] * len(LUA_BLOCK.findall(text))
    outside = LUA_BLOCK.sub("", text)
    for p in TOKEN_PATTERNS:
        if p.pattern.startswith("\\{\\{"):
            continue
        for m in p.finditer(outside):
            t = m.group(0)
            # "50% faster" / "33% chance" are prose, not printf "% f" / "% c".
            if (t.startswith("% ") and m.start() > 0
                    and outside[m.start() - 1].isdigit()):
                continue
            found.append(HOLE.sub(r"{\1}", t))
    return sorted(found)


HANGUL = re.compile(r"[\uac00-\ud7a3]")
LATIN_WORD = re.compile(r"[A-Za-z]{3,}")


REDIRECT = re.compile(r"^\s*<[^<>\n]+>\s*$")
# Quote attributions ("    -Author, _Title_. 1897." and its indented
# continuation lines) stay in the original language by design.
ATTRIBUTION = re.compile(r"(?m)^[ \t]*[-\u2014][ ]?[A-Za-z_\u201c\"'(].*(?:\n[ \t]*\S.*)*")
# "[[other entry]]" includes another entry's text (monstatus, status ...).
INCLUDE = re.compile(r"(?m)^[A-Z_]{3,}:|^w:\d+$|\b__(?:NONE|NEXT)\b|@[^@\n]+@|\[\[[^\[\]\n]+\]\]|\$cmd\[[A-Z_]+\]|\$item\[[^\]\n]+\]")


def hangul_ratio(text: str) -> float:
    """Share of letters that are Hangul (ignores tokens).

    A value that is only a redirect to another entry ("<wolf spider>") is
    language-neutral and counts as fully translated.
    """
    if REDIRECT.match(text):
        return 1.0
    stripped = ATTRIBUTION.sub("", INCLUDE.sub("", text))
    for p in TOKEN_PATTERNS:
        stripped = p.sub("", stripped)
    h = len(HANGUL.findall(stripped))
    lat = sum(len(w) for w in LATIN_WORD.findall(stripped))
    if h + lat == 0:
        return 1.0
    return h / (h + lat)
