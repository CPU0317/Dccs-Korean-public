-- DCSS-Korean in-game smoke test.
-- Run from crawl-ref/source:  ./crawl -test l10n_ko
-- Korean literals are written as UTF-8 byte escapes because the game's
-- script loader re-encodes non-ASCII source bytes.
-- Requires engine/tests/fixtures/*-zz-test.txt in dat/strings/ko/ (CI copies them).

local function last()
  return crawl.messages(1)
end

local function expect(english, korean)
  crawl.mpr(english)
  local got = last()
  assert(string.find(got, korean, 1, true),
         "message '" .. english .. "' -> '" .. got .. "', expected '" .. korean .. "'")
end

-- exact entry
expect("ZZTEST You die...", "\235\139\185\236\139\160\236\157\128 \236\163\189\236\151\136\235\139\164..." --[[ 당신은 죽었다... ]])
-- pattern + noun table + particle (을/를)
expect("ZZTEST You hit the orc.", "\236\152\164\237\129\172\235\165\188 \234\179\181\234\178\169\237\150\136\235\139\164." --[[ 오크를 공격했다. ]])
expect("ZZTEST You hit the goblin.", "\234\179\160\235\184\148\235\166\176\236\157\132 \234\179\181\234\178\169\237\150\136\235\139\164." --[[ 고블린을 공격했다. ]])
-- two holes, word order change, 이/가
expect("ZZTEST The goblin hits the orc.", "\234\179\160\235\184\148\235\166\176\236\157\180 \236\152\164\237\129\172\235\165\188 \234\179\181\234\178\169\237\150\136\235\139\164." --[[ 고블린이 오크를 공격했다. ]])
-- unknown noun (made-up word, never in the noun tables) keeps English,
-- capitalised by the engine, but still gets a particle
expect("ZZTEST You hit the zzblorp.", "Zzblorp\235\165\188 \234\179\181\234\178\169\237\150\136\235\139\164." --[[ Zzblorp를 공격했다. ]])
-- untranslated messages pass through unchanged
expect("ZZTEST nothing matches this line", "ZZTEST nothing matches this line")
-- colour tags survive
crawl.mpr("<red>ZZTEST You hit the orc.</red>")
assert(string.find(last(), "\236\152\164\237\129\172\235\165\188 \234\179\181\234\178\169\237\150\136\235\139\164" --[[ 오크를 공격했다 ]], 1, true), "colour-tagged: " .. last())
-- verb slot + particle carried by the verb + "!!" intensity
expect("ZZTEST The orc ZZbites the goblin!!", "\236\152\164\237\129\172\234\176\128 \234\179\160\235\184\148\235\166\176\236\157\132 \235\172\188\236\151\136\235\139\164!!" --[[ 오크가 고블린을 물었다!! ]])
