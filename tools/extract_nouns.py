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
    for m in re.finditer(r'\{\s*STAFF_[A-Z_]+,\s*"([^"]+)"', prop):
        add(d, f"staff of {m.group(1)}", "staff")
    for _, n in CASE_RETURN.findall(func_body(prop, "string talisman_type_name(int type)")):
        add(d, n, "talisman")
    for m in re.finditer(r'\{\s*GEM_[A-Z_]+,\s*"([^"]+)"', prop):
        add(d, f"{m.group(1)} gem", "gem")
    for w in ("gem", "rune of Zot"):
        add(d, w, "item-name.cc")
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


def branches():
    """Branch short names ("Lair", status line "Lair:3") and long names
    without the article ("Lair of Beasts", "Welcome back to the Lair of
    Beasts!")."""
    d = OrderedDict()
    text = drop_tag34((SRC / "branch-data.h").read_text(encoding="utf-8"))
    for m in re.finditer(r'\{ BRANCH_\w+,.*?"([^"]*)",\s*"([^"]*)",\s*"[^"]*"', text, re.S):
        short, long_ = m.group(1), re.sub(r"^(the|a|an) ", "", m.group(2), flags=re.I)
        add(d, short, "branch-data.h")
        add(d, long_, "branch-data.h")
    return d


def titles():
    """Skill titles shown after the player's name ("Lee the Cutter").
    Titles with @placeholders@ are filled in at run time and skipped."""
    d = OrderedDict()
    text = drop_tag34((SRC / "skills.cc").read_text(encoding="utf-8"))
    body = text[text.index("skill_titles[NUM_SKILLS][7]"):]
    body = body[:body.index("};")]
    for m in re.finditer(r'^\s*\{("[^"]*"(?:,\s*"[^"]*")*)\}', body, re.M):
        for t in re.findall(r'"([^"]*)"', m.group(1))[1:6]:
            if t and "@" not in t:
                add(d, t, "skills.cc skill_titles")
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


ARRAY_RE = re.compile(r'(\w+)\[\]\s*=\s*\{(.*?)\};', re.S)
SKIP_PARTS = {"", "obsolescence", "obsolete", "bugginess", "buggy", "debug",
              "num_special", "bogus", "bug-filled"}


def item_parts():
    """Words item-name.cc puts around item base names: brands and egos
    ("dagger of flaming"), unidentified appearances ("bubbling white
    potion", "jewelled iron wand"), prefixes ("bound", "runed") and the
    inventory status suffixes ("(worn)")."""
    d = OrderedDict()
    text = drop_tag34((SRC / "item-name.cc").read_text(encoding="utf-8"))
    for name, body in ARRAY_RE.findall(text):
        if not re.search(r"brands_verbose|brands_adj|potion_qualifiers|potion_colours"
                         r"|primary_strings|secondary_strings", name):
            continue
        for lit in re.findall(r'"([^"]*)"', body):
            lit = lit.strip()
            if lit not in SKIP_PARTS:
                add(d, lit, f"item-name.cc {name}")
    armour = func_body(text, "const char* special_armour_type_name("
                       "special_armour_type ego, bool terse)")
    missile = func_body(text, "const char* special_missile_type_name("
                        "special_missile_type ego, mbn_type t)")
    # armour: only the non-terse names; missile: the long forms
    for body in (armour.split("    else")[0], missile):
        for lit in re.findall(r'"([^"]*)"', body):
            if lit not in SKIP_PARTS and lit not in ("disperse", "disjunct"):
                add(d, lit, "item-name.cc ego")
    for w in ("bound", "chaotic", "replica", "enchanted", "embroidered", "shiny",
              "dyed", "runed", "glowing", "potion", "scroll", "wand", "ring",
              "amulet", "book", "manual", "staff", "(weapon)", "(offhand)",
              "(worn)", "(quivered)", "(curse)", "parchment",
              "clear"):  # potion colour kept under TAG_MAJOR_VERSION 34
        add(d, w, "item-name.cc name_aux")
    return d


def misc_nouns():
    """Run modes ("Key pressed, stopping explore.") and corpse words
    ("a rat corpse")."""
    d = OrderedDict()
    text = drop_tag34((SRC / "travel.cc").read_text(encoding="utf-8"))
    body = func_body(text, "static const char *_run_mode_name(int runmode)")
    for lit in re.findall(r'"([^"]+)"', body):
        add(d, lit, "travel.cc _run_mode_name")
    for w in ("corpse", "skeleton"):
        add(d, w, "item-name.cc corpse")
    add(d, "unarmed", "newgame.cc weapon choice")
    add(d, "something", "mon-util.cc unseen monster")
    # door words ("Something unseen opens the door."), mon-act.cc
    for w in ("door", "gate", "huge gate", "huge open gate"):
        add(d, w, "mon-act.cc door opening")
    # number_in_words() fills counts in a few messages ("Found three item.")
    for w in ("zero", "one", "two", "three", "four", "five", "six", "seven",
              "eight", "nine", "ten", "eleven", "twelve", "thirteen",
              "fourteen", "fifteen", "sixteen", "seventeen", "eighteen",
              "nineteen", "twenty"):
        add(d, w, "english.cc number_in_words")
    # form flesh names ("You turn to flesh and can act again."), dat/forms
    for f in sorted((SRC / "dat" / "forms").glob("*.yaml")):
        for m in re.finditer(r"^flesh_name:\s*(.+)$", f.read_text(encoding="utf-8"), re.M):
            add(d, m.group(1).strip(), "dat/forms flesh_name")
    add(d, "card", "decks.cc")
    add(d, "(not visited)", "travel.cc feature list")
    for w in ("bauble", "flux bauble", "centipede bauble"):
        add(d, w, "item-name.cc bauble")
    # rune adjectives ("decaying rune of Zot"), item-name.cc rune_type_name
    text = (SRC / "item-name.cc").read_text(encoding="utf-8")
    body = func_body(text, "const char* rune_type_name(short p)")
    for lit in re.findall(r'return "([^"]+)";', body):
        if lit != "buggy":
            add(d, lit + " rune of Zot", "item-name.cc rune_type_name")
    # reflexive pronouns ("fails to defend itself"); english.cc
    for w in ("itself", "himself", "herself", "yourself", "themself",
              "themselves"):
        add(d, w, "english.cc reflexive pronoun")
    # monster projectiles and a few names built in code
    for w in ("sling bullet", "arrow", "bolt", "needle", "stream of webbing",
              "gold piece", "open gate", "large rock"):
        add(d, w, "projectile / built name")
    # known-items menu ("potion of curing (very common)", "unknown potions")
    for w in ("(very common)", "(common)", "(uncommon)", "(rare)",
              "(very rare)", "unknown", "magical staff", "magical", "spellbook"):
        add(d, w, "known-items menu")
    inv = drop_tag34((SRC / "invent.cc").read_text(encoding="utf-8"))
    body = func_body(inv, "const char *item_class_name(int type, bool terse)")
    for lit in re.findall(r'"([^"]+)"', body):
        add(d, lit, "invent.cc item_class_name")
    return d


def mon_status():
    """Monster status words shown after names ("goblin (wandering)") and in
    the targeter ("control wrested from you")."""
    d = OrderedDict()
    text = drop_tag34((SRC / "mon-info-flag-name.h").read_text(encoding="utf-8"))
    for row in re.findall(r'\{\s*MB_\w+\s*,(.*?)\}', text):
        for lit in re.findall(r'"([^"]*)"', row):
            if lit:
                add(d, lit, "mon-info-flag-name.h")
    text = (SRC / "mon-info.cc").read_text(encoding="utf-8")
    body = func_body(text, "void mons_conditions_string(")
    for row in re.findall(r'\{MB_UNSAFE,(.*?)\}', body, re.S):
        for lit in re.findall(r'"([^"]*)"', row):
            if lit:
                add(d, lit, "mon-info.cc equipment")
    # Name prefixes ("helpless goblin", "ghostly orc") from common_name().
    body = func_body(text, "string monster_info::common_name(")
    for lit in re.findall(r'ss << "([a-z]+) ";', body):
        add(d, lit, "mon-info.cc common_name")
    return d


def _god_power_strings():
    text = drop_tag34((SRC / "religion.cc").read_text(encoding="utf-8"))
    body = func_body(text, "const vector<vector<god_power>> & get_all_god_powers()")
    out = []
    for m in re.finditer(r'"((?:[^"\\]|\\.)*)"(?:\s*"((?:[^"\\]|\\.)*)")*', body):
        lit = "".join(re.findall(r'"((?:[^"\\]|\\.)*)"', m.group(0)))
        lit = lit.replace('\\"', '"')
        if lit:
            out.append(lit)
    return out


def god_power_phrases():
    """Lowercase god power phrases: "You can {phrase}." (religion.cc)."""
    d = OrderedDict()
    for lit in _god_power_strings():
        if not lit[0].isupper():
            add(d, lit, "religion.cc god_powers")
    return d


def god_power_sentences():
    """Whole-sentence god powers, shown in messages and on the god screen."""
    d = OrderedDict()
    for k in ("You can {0:noun}.", "You can now {0:noun}.",
              "You can no longer {0:noun}."):
        d[k] = (k, "religion.cc god_power::display / describe-god.cc")
    for lit in _god_power_strings():
        if lit[0].isupper() and lit not in d:
            d[lit] = (lit, "religion.cc god_powers")
    return d


def abilities():
    """Ability names (ability.cc Ability_list), shown on the ability menu."""
    d = OrderedDict()
    text = drop_tag34((SRC / "ability.cc").read_text(encoding="utf-8"))
    for m in re.finditer(r'\{\s*ABIL_[A-Z0-9_]+,\s*"([^"]+)"', text):
        add(d, m.group(1), "ability.cc Ability_list")
    return d


def god_titles():
    """Piety rank titles (describe-god.cc divine_title), god screen."""
    d = OrderedDict()
    text = drop_tag34((SRC / "describe-god.cc").read_text(encoding="utf-8"))
    i = text.index("static const char *divine_title[][8]")
    for lit in re.findall(r'"([^"]+)"', text[i:text.index("};", i)]):
        add(d, lit, "describe-god.cc divine_title")
    return d


def cloud_names():
    """Cloud names ("a cloud of blazing flames"), terse and verbose."""
    d = OrderedDict()
    text = (SRC / "cloud.cc").read_text(encoding="utf-8")
    start = text.index("static const cloud_data clouds[]")
    body = text[start:text.index("};", start)]
    for m in re.finditer(r'\{\s*"([^"]+)",\s*(?:"([^"]+)"|nullptr)', body):
        for lit in m.groups():
            if lit and lit != "?":
                add(d, lit, "cloud.cc clouds[]")
    return d


def card_names():
    """Card names from decks.cc card_name() ("You have drawn Velocity.")."""
    d = OrderedDict()
    text = (SRC / "decks.cc").read_text(encoding="utf-8")
    body = func_body(text, "const char* card_name(card_type card)")
    for lit in re.findall(r'return "([^"]+)";', body):
        if "buggy" not in lit:
            add(d, lit, "decks.cc card_name")
    return d


def mutation_names():
    """Mutation short names for the '%' screen ("tough skin 2"), from
    mutation-data.h, and the fake mutations built in mutation.cc."""
    d = OrderedDict()
    text = drop_tag34((SRC / "mutation-data.h").read_text(encoding="utf-8"))
    for m in re.finditer(r'\{\s*MUT_\w+\s*,[^,]*,[^,]*,[^"]*?"([^"]+)"', text):
        add(d, m.group(1), "mutation-data.h short_desc")
    mut = (SRC / "mutation.cc").read_text(encoding="utf-8")
    for lit in re.findall(r'(?:push_back|_mut\s*=)\(?\s*\{\s*"([^"]+)"', mut):
        add(d, lit, "mutation.cc fake mutation")
    return d


def unrand_names():
    """Unrandart names and unidentified appearances from art-data.txt
    ("Singing Sword", "great serpentine sword")."""
    d = OrderedDict()
    text = (SRC / "art-data.txt").read_text(encoding="utf-8")
    for m in re.finditer(r"^(NAME|APPEAR):\s*(.+?)\s*$", text, re.M):
        if "DUMMY" not in m.group(2):
            add(d, m.group(2), "art-data.txt " + m.group(1))
    return d


def status_names():
    """Player status words for the '@' line of the '%' screen ("berserking",
    "very quick"): duration-data.h short_text and status.cc short_text."""
    d = OrderedDict()
    text = drop_tag34((SRC / "duration-data.h").read_text(encoding="utf-8"))
    for m in re.finditer(r'\{\s*DUR_\w+,\s*[\w|]+,\s*"[^"]*",\s*"([^"]+)"', text):
        add(d, m.group(1), "duration-data.h short_text")
    st = (SRC / "status.cc").read_text(encoding="utf-8")
    for lit in re.findall(r'short_text\s*=\s*"([^"]+)"', st):
        add(d, lit, "status.cc short_text")
    for w in ("very quick", "quick", "slow", "very slow", "no striking features"):
        add(d, w, "output.cc movement speed")
    return d


def shop_types():
    """Shop names after the keeper's name ("Zitusche's Weapon Emporium"):
    shopping.cc shop_type_name + _shop_type_suffix."""
    d = OrderedDict()
    text = drop_tag34((SRC / "shopping.cc").read_text(encoding="utf-8"))
    types = [n for _, n in CASE_RETURN.findall(func_body(text, "string shop_type_name(shop_type type)"))
             if n != "Bug"]
    body = func_body(text, "static const char *_shop_type_suffix(shop_type type, const coord_def &where)")
    suffixes = [x for x in re.findall(r'"([^"]*)"', body) if x]
    plain = ("General Store", "Assorted Antiques", "Distillery")
    for t in types:
        if t in plain:
            add(d, t, "shopping.cc shop_type_name")
        else:
            for sfx in suffixes:
                add(d, f"{t} {sfx}", "shopping.cc shop_type_name + suffix")
    return d


def keyhelp():
    """Command descriptions on the key help screens (command.cc
    _add_command): "<w>o</w>      : auto-explore"."""
    d = OrderedDict()
    text = drop_tag34((SRC / "command.cc").read_text(encoding="utf-8"))
    for m in re.finditer(r'_add_command\(cols, \d, [A-Z_]+,\s*"((?:[^"\\]|\\.)*)"', text):
        desc = m.group(1).replace("\\n", "")
        if desc:
            d.setdefault(desc.lower(), (desc, "command.cc _add_command"))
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
                     ("nouns-species.txt", species), ("nouns-backgrounds.txt", backgrounds),
                     ("nouns-titles.txt", titles), ("nouns-branches.txt", branches),
                     ("nouns-itemparts.txt", item_parts),
                     ("nouns-misc.txt", misc_nouns),
                     ("nouns-monstatus.txt", mon_status),
                     ("nouns-godpowers.txt", god_power_phrases),
                     ("nouns-abilities.txt", abilities),
                     ("nouns-godtitles.txt", god_titles),
                     ("nouns-shops.txt", shop_types),
                     ("nouns-clouds.txt", cloud_names),
                     ("nouns-cards.txt", card_names),
                     ("nouns-mutations.txt", mutation_names),
                     ("nouns-statuses.txt", status_names),
                     ("nouns-unrands.txt", unrand_names),
                     ("nouns-keyhelp.txt", keyhelp)):
        d = OrderedDict((k, v) for k, v in fn().items() if k not in seen)
        seen.update(d)
        n = write(name, d)
        total += n
        print(f"{name}: {n}")
    n = write("shared-godpowers.txt", god_power_sentences())
    print(f"shared-godpowers.txt: {n}")
    print(f"total {total}")


if __name__ == "__main__":
    main()
