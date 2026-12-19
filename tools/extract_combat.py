#!/usr/bin/env python3
"""Generate the melee combat reference from the original 0.35.0 source.

    tools/extract_combat.py [upstream/stone_soup-0.35.0/source]

Melee messages are assembled from pieces in melee-attack.cc
("You %s %s%s%s%s%s%s" = verb, target, degree, weapon, ...), so the
generic message extractor only sees useless keys like "{0} {1} {2}{3}".
The final sentences, however, are regular. This tool writes:

  reference/en/strings/verbs-combat.txt
      every attack verb, in the player form ("slice") and the monster form
      ("slices"). Translators give the Korean predicate INCLUDING the
      object particle: "bites" -> "{을} 물었다",
      "releases spores at" -> "에게 포자를 뿜었다".

  reference/en/strings/messages-combat-core.txt
      sentence keys that use {N:verb} slots, plus one key per special
      verb+degree pair ("You dice {0} like an onion."). Intensity
      punctuation (! / !! / !!!) needs no extra keys: the engine retries
      such messages with '.' and restores the marks.
"""
from __future__ import annotations

import re
import sys
from collections import OrderedDict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "upstream" / "stone_soup-0.35.0" / "source"
OUT = ROOT / "reference" / "en" / "strings"


def third_person(verb: str) -> str:
    """english.cc::conjugate_verb(verb, false) for attack verbs."""
    if " " in verb:
        first, rest = verb.split(" ", 1)
        return third_person(first) + " " + rest
    if verb.endswith(("f", "fe", "y")):
        return verb + "s"
    if verb.endswith(("s", "x", "z", "ch", "sh")):
        return verb + "es"
    return verb + "s"


def strip_tag34(text: str) -> str:
    return re.sub(r"#if TAG_MAJOR_VERSION == 34.*?#endif", "", text, flags=re.S)


def main():
    melee = strip_tag34((SRC / "melee-attack.cc").read_text(encoding="utf-8"))
    verbs: "OrderedDict[str, str]" = OrderedDict()     # player verbs (base form)
    mverbs: "OrderedDict[str, str]" = OrderedDict()    # monster verbs (base form)
    pairs: "OrderedDict[tuple, str]" = OrderedDict()   # (verb, degree) -> source

    def addv(v, src, table=None):
        v = v.strip()
        if v and re.fullmatch(r"[a-z][a-z' -]*", v):
            (verbs if table is None else table).setdefault(v, src)

    # player weapon verbs: attack_verb = "x" / ternaries on such lines
    for line in melee.split("\n"):
        if "attack_verb" in line and "=" in line:
            for v in re.findall(r'"([^"]+)"', line):
                addv(v, "melee-attack.cc attack_verb")
    # {"verb", "degree"} tables
    for v, d in re.findall(r'\{\s*"([a-z][a-z -]*)",\s*"([^"]*)"\s*\}', melee):
        addv(v, "melee-attack.cc *_desc")
        if d:
            pairs.setdefault((v, d), "melee-attack.cc *_desc")
    # single verb + degree assignments inside one if-block
    for m in re.finditer(r'attack_verb\s*=\s*"([^"]+)";\s*\n\s*verb_degree\s*=\s*"([^"]+)";', melee):
        pairs.setdefault((m.group(1), m.group(2)), "melee-attack.cc")
    # auxiliary attacks: AuxAttackType(dmg, chance, "name") and get_verb overrides
    for v in re.findall(r'AuxAttackType\(\s*-?\d+\s*,\s*-?\d+\s*,\s*"([^"]+)"\s*\)', melee):
        addv(v, "aux attack")
    for body in re.findall(r"string get_verb\(\) const[^{]*\{(.*?)\n    \}", melee, re.S):
        for v in re.findall(r'"([^"]+)"', body):
            addv(v, "aux attack get_verb")
    # forms (dat/forms/*.yaml unarmed_verbs) and named verb sets (transform.cc)
    for y in sorted((SRC / "dat" / "forms").glob("*.yaml")):
        m = re.search(r"^unarmed_verbs:\s*\[(.*?)\]", y.read_text(encoding="utf-8"), re.M)
        if m:
            for v in m.group(1).split(","):
                addv(v.strip().strip('"'), f"dat/forms/{y.name}")
    trans = (SRC / "transform.cc").read_text(encoding="utf-8")
    for args in re.findall(r"FormAttackVerbs\(([^;]*?)\)", trans, re.S):
        for v in re.findall(r'"([^"]+)"', args):
            addv(v, "transform.cc FormAttackVerbs")
    # monster attack verbs (mon-util.cc attack_types), used conjugated
    mon = strip_tag34((SRC / "mon-util.cc").read_text(encoding="utf-8"))
    body = mon[mon.index("static const char *attack_types[]"):]
    body = body[:body.index("};")]
    for v in re.findall(r'"([^"]+)"', body):
        if "," in v or " or " in v:      # "hit, bite, peck, or gore": descriptions only
            continue
        addv(v, "mon-util.cc attack_types", mverbs)
    # melee_attack::mons_attack_verb() special cases (klown, tentacles, ...)
    i = melee.index("string melee_attack::mons_attack_verb()")
    j = melee.index("\n}\n", i)
    for v in re.findall(r'"([^"]+)"', melee[i:j]):
        addv(v, "melee-attack.cc mons_attack_verb", mverbs)

    # --- verbs-combat.txt -------------------------------------------------
    lines = ["# 자동 생성: tools/extract_combat.py (DCSS 0.35.0 원본 소스)",
             "# 값 = 목적어 조사를 포함한 한국어 서술어. 예) bites -> {을} 물었다 / releases spores at -> 에게 포자를 뿜었다",
             "# 플레이어 형(slice)과 몬스터 형(slices)을 모두 번역한다."]
    forms = OrderedDict()
    for v, src in verbs.items():
        forms.setdefault(v, f"{src} (player)")
    for v, src in mverbs.items():
        forms.setdefault(third_person(v), f"{src} (monster)")
    for k, src in forms.items():
        lines += ["%%%%", f"# {src}", k, "", k]
    lines.append("%%%%")
    (OUT / "verbs-combat.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")

    # --- messages-combat-core.txt ----------------------------------------
    core = [
        ("You {0:verb} {1}.", "melee-attack.cc announce_hit (player)"),
        ("You {0:verb} {1} with {2}.", "player, off-hand weapon"),
        ("Your tendrils {0:verb} {1}.", "player_announce_aux_hit (medusa stinger)"),
        ("{0} {1:verb} you.", "announce_hit (monster)"),
        ("{0} {1:verb} {2}.", "announce_hit (monster vs monster)"),
        ("{0} {1:verb} you with {2}.", "monster with weapon"),
        ("{0} {1:verb} {2} with {3}.", "monster with weapon"),
        ("{0} {1:verb} you from afar.", "reaching attack"),
        ("{0} {1:verb} {2} from afar.", "reaching attack"),
        ("{0} {1:verb} you from afar with {2}.", "reaching attack with weapon"),
        ("{0} {1:verb} {2} from afar with {3}.", "reaching attack with weapon"),
        ("{0} stealthily {1:verb} you.", "vampire thrall stab"),
        ("{0} stealthily {1:verb} {2}.", "vampire thrall stab"),
        ("You miss {0}.", "player_warn_miss"),
        ("You completely miss {0}.", "player_warn_miss"),
        ("You closely miss {0}.", "player_warn_miss"),
        ("You barely miss {0}.", "player_warn_miss"),
        ("You miss {0} with {1}.", "player_warn_miss, off-hand"),
        ("{0} misses you.", "monster miss"),
        ("{0} completely misses you.", "monster miss"),
        ("{0} closely misses you.", "monster miss"),
        ("{0} barely misses you.", "monster miss"),
        ("{0} misses {1}.", "monster miss"),
        ("{0} completely misses {1}.", "monster miss"),
        ("{0} closely misses {1}.", "monster miss"),
        ("{0} barely misses {1}.", "monster miss"),
    ]
    for (v, d), src in pairs.items():
        sep = "" if d[:1] in ("'", ",") else " "
        core.append((f"You {v} {{0}}{sep}{d}.", f"{src} (verb + degree)"))
    lines = ["# 자동 생성: tools/extract_combat.py",
             "# {N:verb} 칸은 verbs-combat.txt 의 동사만 맞는다. 동사 번역에 조사가 들어 있으므로",
             "# 템플릿은 '{1}{0}.'처럼 목적어 바로 뒤에 동사를 붙인다. 예) You {0:verb} {1}. -> {1}{0}.",
             "# 끝의 ! / !! / !!! 는 엔진이 자동 처리하므로 '.' 형태만 번역하면 된다."]
    for k, src in core:
        lines += ["%%%%", f"# {src}", k, "", k]
    lines.append("%%%%")
    (OUT / "messages-combat-core.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"verbs: player {len(verbs)}, monster {len(mverbs)} -> {len(forms)} entries; core keys: {len(core)} "
          f"({len(pairs)} verb+degree)")


if __name__ == "__main__":
    main()
