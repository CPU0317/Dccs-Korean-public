#!/usr/bin/env python3
"""Wrap long lines of a Korean reST document at 74 screen columns.

Translators write each paragraph on one line; this keeps the indentation
(and the hanging indent of "- " list items) and breaks at spaces, counting
Hangul as two columns. Simple tables (lines starting with "====") and the
lines between them are left alone.

    python3 tools/wrap_rst_ko.py FILE   (rewrites FILE in place)
"""
import re
import sys
import unicodedata

LIMIT = 74


def width(s):
    return sum(2 if unicodedata.east_asian_width(c) in "WF" else 1 for c in s)


def wrap(line):
    m = re.match(r"^( *)(- )?(.*)$", line)
    ind, bullet, text = m.group(1), m.group(2) or "", m.group(3)
    first = ind + bullet
    cont = ind + " " * len(bullet)
    words = text.split(" ")
    out, cur = [], first
    for w in words:
        trial = (cur + " " + w) if cur.strip() else cur + w
        if width(trial) > LIMIT and cur.strip():
            out.append(cur.rstrip())
            cur = cont + w
        else:
            cur = trial
    out.append(cur.rstrip())
    return out


def main(path):
    lines = open(path, encoding="utf-8").read().split("\n")
    out, in_table = [], False
    for line in lines:
        if line.startswith("====") and "  " in line:
            in_table = not in_table if out and not out[-1].startswith("====") else in_table
            out.append(line)
            continue
        if in_table or width(line) <= LIMIT or re.match(r"^[*=#+\-^~]{5,}$", line):
            out.append(line)
        else:
            out.extend(wrap(line))
    open(path, "w", encoding="utf-8").write("\n".join(out))


if __name__ == "__main__":
    main(sys.argv[1])
