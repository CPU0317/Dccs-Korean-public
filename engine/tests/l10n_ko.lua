-- DCSS-Korean in-game smoke test.
-- Run from crawl-ref/source:  ./crawl -test l10n_ko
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
expect("ZZTEST You die...", "당신은 죽었다...")
-- pattern + noun table + particle (을/를)
expect("ZZTEST You hit the orc.", "오크를 공격했다.")
expect("ZZTEST You hit the goblin.", "고블린을 공격했다.")
-- two holes, word order change, 이/가
expect("ZZTEST The goblin hits the orc.", "고블린이 오크를 공격했다.")
-- unknown noun keeps English but still gets a particle
expect("ZZTEST You hit the gnoll.", "gnoll을 공격했다.")
-- untranslated messages pass through unchanged
expect("ZZTEST nothing matches this line", "ZZTEST nothing matches this line")
-- colour tags survive
crawl.mpr("<red>ZZTEST You hit the orc.</red>")
assert(string.find(last(), "오크를 공격했다", 1, true), "colour-tagged: " .. last())
