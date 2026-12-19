#!/usr/bin/env python3
"""Korean-aware port of crawl-ref/source/util/unrest.pl.

Turns docs/crawl_manual.rst into the plain-text crawl_manual.txt that the
in-game help (?*) shows. Same rules as unrest.pl, but line widths count
screen columns (Hangul = 2), so Korean lines wrap at 75 columns too.

    python3 tools/unrest_ko.py < crawl_manual.rst > crawl_manual.txt
    python3 tools/unrest_ko.py --ko < ko/crawl_manual.rst > crawl_manual.txt

--ko writes the fixed headings (title line, contents, appendices) in
Korean; without it the output matches unrest.pl byte for byte.
"""
import re
import sys
import unicodedata


def width(s):
    return sum(2 if unicodedata.east_asian_width(c) in "WF" else 1 for c in s)


def main():
    ko = "--ko" in sys.argv[1:]
    t = sys.stdin.read().replace("\r\n", "\n")
    t = re.sub(r":http: ``(.+)``", r"\1", t)
    t = re.sub(r":telnet: ``(.+)``", r"telnet:  \1", t)
    t = re.sub(r":ssh: ``(.+)``", r"ssh:     \1", t)
    t = re.sub(r":tiles: ``(.+)``", r"tiles:   \1", t)
    t = t.replace(".. note::", "Note: ")
    t = re.sub(r"`([^_])\.\s+(.*?)`_", r'\1. "\2"', t, flags=re.S)
    t = re.sub(r"`(.+)`_", r'"\1"', t)
    for a, b in (("&lt;", "<"), ("&gt;", ">"), ("&quot;", '"'), ("&amp;", "&")):
        t = t.replace(a, b)
    t = re.sub(r"&#0*39;", "'", t)
    t = re.sub(r"\\(.)", r"\1", t)

    contents = "목차\n----\n" if ko else "Contents\n--------\n"
    for m in re.finditer(r"\*{9,}\n(.\. .+)\n\*{9,}", t):
        num, title = re.match(r"(.)\. (.+)", m.group(1)).groups()
        if num == "1":
            contents += "\n부록\n" if ko else "\nAppendices\n"
        contents += "%s.      %s\n" % (num, title)
    t = t.replace(".. contents::\n   :depth: 5", contents, 1)

    head = ("                       DUNGEON CRAWL Stone Soup\n"
            + ("                              - 설명서 -\n" if ko else
               "                            - the manual -\n"))
    t = re.sub(r"\+{9,}\n[^\n]+\n\+{9,}\n", lambda m: head, t, count=1)
    t = re.sub(r"#{9,}\n[^\n]+\n#{9,}\n\n", "", t, count=1)

    dashes = "-" * 72

    def centre(m):
        num, title = m.group(1), m.group(2)
        pad = max(0, 36 - width(title) // 2)
        return "%s\n%s.%s%s\n%s" % (dashes, num, " " * pad, title.upper(), dashes)

    t = re.sub(r"\*{9,}\n(.)\. (.*)\n\*{9,}", centre, t)

    out = []
    ls, rem = "", ""
    for line in t.split("\n"):
        line = line.rstrip()
        s, body = re.match(r"^( *)(.*)$", line).groups()
        if s != ls or body == "":
            cur = (ls + rem).rstrip()
            if cur:
                out.append(cur)
            rem = ""
        ls = s
        full = s + rem + body
        # longest prefix of at most 75 columns that ends at a space or the end
        cut, w, best = None, 0, None
        for i, c in enumerate(full):
            if c.isspace() and w <= 75:
                best = i
            w += width(c)
            if w > 75:
                break
        else:
            best = len(full)
        if best is None:
            best = len(full)
        first, rest = full[:best], full[best:]
        out.append(first.rstrip())
        rem = (rest.strip() + " ") if rest.strip() else ""
        rem = rem.lstrip()
    while out and out[-1] == "":
        out.pop()
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
