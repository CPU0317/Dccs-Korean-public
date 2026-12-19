# GLOSSARY — 용어집 (확정판, 2026-12-19)

DCSS 0.35.0 한글화의 표기 기준. 번역·검수는 이 표를 따른다. 새 용어는 같은 PR에서 여기에 추가한다.

## 형식 규칙 (검증기가 읽는다)

- 표의 열 순서: `English | 한국어 | 금지 표현 | 비고`
- `금지 표현` 열의 단어가 번역문에 나오면 `tools/validate.py`가 경고(W2)를 낸다. 여러 개는 `,`로 구분.
- 영문은 게임 원문 표기(단수형) 그대로.

## 표기 원칙

1. **고유명사(신·고유 몬스터·판데모니움 군주 등)는 음차**한다. 2014년 구 번역의 음차(키쿠바쿠드하, 체이브리아도스 등)를 유지한다.
2. **판타지 종족 이름은 통용 음차**(드라코니언, 스프리건, 옥토포드)를, **뜻이 분명한 일반어는 번역**(Human→인간, Mummy→미라)한다.
3. **외래어 표기는 국립국어원 표기법을 따르되 게임계 관용**이 굳은 것은 관용을 쓴다(트롤, 고블린, 켄타우로스).
4. 같은 영문은 어디서나 같은 한글로 쓴다(명사 표·설명 DB·메시지 공통).
5. 숫자·기호·키 이름(`Ctrl`, `Tab`, `@`)은 그대로 둔다.

## 문체

| 구분 | 규칙 | 예 |
|---|---|---|
| 게임 메시지 | 평서체 `~했다`, `~한다` | You hit the orc. → 오크를 공격했다. |
| 설명문 | 평서체 `~이다`, `~한다` | |
| 플레이어 지칭 | "당신". 생략 가능하면 생략 | |
| 확인 질문 | `~하겠습니까?` (시스템 확인 질문만) | Really quit? → 정말 종료하겠습니까? |
| 조사 | 카탈로그에선 `{0:을}` 사용, "을(를)" 병기 금지 | |
| 몬스터 대사 | 화자 성격에 맞는 반말·하오체 허용 | |

## 핵심 시스템 용어

| English | 한국어 | 금지 표현 | 비고 |
|---|---|---|---|
| you | 당신 | | 생략 우선. "너"·"그대"는 대사에서만 (그대로 등과 겹쳐 자동 검사 제외) |
| Orb of Zot | 조트의 오브 | 조트의 구슬 | |
| rune | 룬 | | |
| god | 신 | | |
| piety | 신앙심 | | |
| worship | 숭배 | | |
| skill | 기술 | 스킬 | |
| spell | 주문 | 스펠 | |
| spell level | 주문 레벨 | | |
| ability | 능력 | 어빌리티 | |
| mutation | 변이 | 뮤테이션 | |
| polymorph | 변형 | | 변이(mutation)와 구분 |
| willpower | 의지력 | | 구 magic resistance |
| health / HP | 체력 | 히트포인트 | life force는 생명력 |
| magic / MP | 마력 | 매직포인트 | |
| Armour Class (AC) | 방어도 | | AC 병기 허용 |
| Evasion (EV) | 회피 | | EV 병기 허용 |
| Shield (SH) | 방패 | | SH 병기 허용 |
| Strength / Intelligence / Dexterity | 힘 / 지능 / 민첩 | | |
| experience level (XL) | 경험 레벨 | | |
| experience | 경험치 | | |
| stealth | 은신 | | |
| noise | 소음 | | |
| turn | 턴 | | |
| level (dungeon floor) | 층 | | "D:3" 표기는 그대로 |
| stairs (down/up) | 내려가는/올라가는 계단 | | |
| altar | 제단 | | |
| portal | 차원문 | 포탈 | |
| trap | 함정 | | |
| corpse | 시체 | | |
| gold | 금화 | | |
| inventory | 소지품 | 인벤토리 | |
| autoexplore | 자동 탐색 | | |
| travel | 이동 | | 자동 이동 |
| rest | 휴식 | | |
| invisible | 투명한 | | |
| poison | 독 | | |
| resistance (rF+ 등) | 저항 | | 기호 rF+는 그대로 |
| contamination | 마력 오염 | | |
| damnation | 저주 | | 지옥의 부정한 힘(피해 종류). 몬스터 설명 관례. 저주 마법(Hexes)과 문맥으로 구분 |
| negative energy | 음에너지 | | |
| Doom (상태) | 파멸 | | 파멸 수치가 100%에 이르면 재앙. Doom Bolt=파멸의 탄환 |
| line of fire / line of sight | 사선 / 시야 | | |
| status effect | 상태 효과 | | |
| summon | 소환하다 | | |
| ally | 아군 | | |
| unique (monster) | 고유 몬스터 | | |

## 아이템

| English | 한국어 | 금지 표현 | 비고 |
|---|---|---|---|
| weapon | 무기 | | |
| armour | 방어구 | | 갑옷 한 벌은 "갑옷" |
| potion | 물약 | 포션 | "potion of X" → "X 물약" |
| scroll | 두루마리 | 스크롤 | "scroll of X" → "X 두루마리" |
| wand | 마법봉 | 완드 | "wand of X" → "X 마법봉" |
| ring | 반지 | | |
| amulet | 목걸이 | 아뮬렛 | |
| staff (magical) | 지팡이 | | 무기 quarterstaff(쿼터스태프)와 구분 |
| spellbook / book | 주문서 | | |
| talisman | 부적 | | |
| misc item (evocable) | 마도구 | | |
| artefact | 아티팩트 | | |
| unrandart | 고유 아티팩트 | | |
| brand (weapon) | 속성 | 브랜드 | |
| ego (armour) | 속성 | 에고 | |
| "X of Y" (brand/ego) | "Y의 X" | | "dagger of flaming" → "화염의 단검", 개수는 뒤에: "물약 3개" |
| scroll labelled X | 'X' 두루마리 | | 미감정 두루마리 이름은 원문 그대로 |
| corpse | 시체 | | "rat corpse" → "쥐 시체" |
| enchantment (+3) | 강화 수치 | | |
| ammunition / missile | 탄환 | | 화살·돌 등 투사체 총칭 |
| gizmo | 기즈모 | | 주조술사 전용 장치 |

## 기술 (Skills)

| English | 한국어 | 금지 표현 | 비고 |
|---|---|---|---|
| Fighting | 전투 | | |
| Short Blades | 단검류 | | |
| Long Blades | 장검류 | | |
| Axes | 도끼류 | | |
| Maces & Flails | 둔기류 | | |
| Polearms | 장병기 | | |
| Staves | 봉술 | | |
| Ranged Weapons | 원거리 무기 | | |
| Throwing | 투척 | | |
| Armour (skill) | 갑옷 착용 | | |
| Dodging | 회피술 | | |
| Shields (skill) | 방패술 | | |
| Stealth (skill) | 은신술 | | |
| Unarmed Combat | 맨손 격투 | | |
| Spellcasting | 주문 시전 | | |
| Conjurations | 파괴 마법 | | |
| Hexes | 저주 마법 | | |
| Summonings | 소환 마법 | | |
| Necromancy | 강령술 | | |
| Translocations | 공간 마법 | | |
| Forgecraft | 주조 마법 | | |
| Fire Magic | 화염 마법 | | |
| Ice Magic | 냉기 마법 | | |
| Air Magic | 대기 마법 | | |
| Earth Magic | 대지 마법 | | |
| Alchemy | 연금술 | | |
| Invocations | 기원술 | | |
| Evocations | 마도구술 | | |
| Shapeshifting | 변신술 | | |

## 종족 (Species)

| English | 한국어 | 금지 표현 | 비고 |
|---|---|---|---|
| Armataur | 아르마타우르 | | |
| Barachi | 바라키 | | |
| Coglin | 코글린 | | |
| Deep Elf | 딥 엘프 | | |
| Demigod | 반신 | | |
| Demonspawn | 데몬스폰 | | |
| Djinni | 지니 | | |
| Draconian | 드라코니언 | | 색: 붉은·흰·초록·노란·회색·검은·보라·창백한·얼룩 드라코니언 |
| Felid | 펠리드 | | |
| Formicid | 포르미시드 | | |
| Gale Centaur | 질풍 켄타우로스 | | |
| Gargoyle | 가고일 | | |
| Gnoll | 놀 | | |
| Human | 인간 | | |
| Kobold | 코볼트 | 코볼드 | |
| Merfolk | 머포크 | | |
| Minotaur | 미노타우로스 | | |
| Mountain Dwarf | 산악 드워프 | | |
| Mummy | 미라 | | |
| Naga | 나가 | | |
| Octopode | 옥토포드 | | |
| Oni | 오니 | | |
| Poltergeist | 폴터가이스트 | | |
| Revenant | 레버넌트 | | |
| Spriggan | 스프리건 | | |
| Tengu | 텐구 | | |
| Troll | 트롤 | | |
| Vine Stalker | 덩굴 추적자 | | |
| Centaur / Deep Dwarf / Ghoul / Halfling / High Elf / Hill Orc / Lava Orc / Sludge Elf / Vampire | 켄타우로스 / 딥 드워프 / 구울 / 하플링 / 하이 엘프 / 언덕 오크 / 용암 오크 / 슬러지 엘프 / 뱀파이어 | | 0.35.0에서 선택 불가(구버전) |

## 직업 (Backgrounds)

| English | 한국어 | 금지 표현 | 비고 |
|---|---|---|---|
| Fighter | 전사 | | |
| Gladiator | 검투사 | | |
| Monk | 수도승 | | |
| Hunter | 사냥꾼 | | |
| Brigand | 무법자 | | |
| Berserker | 광전사 | | |
| Chaos Knight | 혼돈의 기사 | | |
| Cinder Acolyte | 잿불 수행자 | | |
| Reaver | 약탈자 | | |
| Hedge Wizard | 떠돌이 마법사 | | |
| Conjurer | 파괴술사 | | |
| Summoner | 소환술사 | | |
| Necromancer | 강령술사 | | |
| Forgewright | 주조술사 | | |
| Fire Elementalist | 화염 정령술사 | | |
| Ice Elementalist | 냉기 정령술사 | | |
| Air Elementalist | 대기 정령술사 | | |
| Earth Elementalist | 대지 정령술사 | | |
| Alchemist | 연금술사 | | |
| Enchanter | 현혹술사 | | |
| Hexslinger | 저주 사수 | | |
| Warper | 공간술사 | | |
| Mystic | 신비술사 | | |
| Artificer | 마도구사 | | |
| Shapeshifter | 변신술사 | | |
| Delver | 심층 탐사자 | | |
| Stalker | 추적자 | | |
| Wanderer | 방랑자 | | |

## 지역 (Branches)

| English | 한국어 | 금지 표현 | 비고 |
|---|---|---|---|
| Dungeon | 던전 | | |
| Temple (Ecumenical Temple) | 신전 (만신전) | | |
| Orcish Mines | 오크 광산 | | |
| Elven Halls | 엘프 전당 | | |
| Lair (of Beasts) | 짐승 소굴 | | |
| Swamp | 늪 | | |
| Shoals | 여울 | | |
| Snake Pit | 뱀 구덩이 | | |
| Spider Nest | 거미 둥지 | | |
| Slime Pits (Pits of Slime) | 점액 구덩이 | 슬라임 피트 | |
| Vaults | 금고 | 볼트 | |
| Crypt | 지하 묘지 | 크립트 | |
| Tomb (of the Ancients) | 고대인의 무덤 | | |
| Depths | 심층부 | | |
| Hell (Vestibule of Hell) | 지옥 (지옥 현관) | | |
| Dis (Iron City of Dis) | 디스 (강철 도시 디스) | | |
| Gehenna | 게헨나 | | |
| Cocytus | 코키투스 | | |
| Tartarus | 타르타로스 | | |
| Zot (Realm of Zot) | 조트 (조트의 영역) | | |
| Abyss | 어비스 | | 구 번역 관례 |
| Pandemonium | 판데모니움 | | |
| Ziggurat | 지구라트 | | |
| Bazaar | 시장 | 바자 | |
| Trove (treasure trove) | 보물고 | | |
| Sewer | 하수도 | | |
| Ossuary | 납골당 | | |
| Bailey | 성채 안뜰 | | |
| Gauntlet | 시련장 | | |
| Ice Cave | 얼음 동굴 | | |
| Volcano | 화산 | | |
| Wizlab (wizard's laboratory) | 마법사의 연구실 | | |
| Desolation (of Salt) | 소금 황무지 | | |
| Crucible (of Flesh) | 살덩이 도가니 | | |
| Necropolis | 망자의 도시 | | |
| Gulch (gutter gulch) | 하수 협곡 | | |
| Arena | 투기장 | | |

## 신 (Gods)

| English | 한국어 | 금지 표현 | 비고 |
|---|---|---|---|
| Zin | 진 | | |
| The Shining One | 빛나는 자 | | |
| Kikubaaqudgha | 키쿠바쿠드하 | 키쿠바쿠드가 | 구 번역 관례 |
| Yredelemnul | 이레델렘눌 | | |
| Xom | 좀 | | |
| Vehumet | 베후멧 | | |
| Okawaru | 오카와루 | | |
| Makhleb | 마클렙 | | |
| Sif Muna | 시프 무나 | 시프무나 | |
| Trog | 트로그 | | |
| Nemelex Xobeh | 네멜렉스 조베 | | |
| Elyvilon | 엘리빌론 | | |
| Lugonu | 루고누 | | |
| Beogh | 베오그 | | |
| Jiyva | 지바 | | |
| Fedhas Madash | 페다스 마다시 | | 약칭 페다스 |
| Cheibriados | 체이브리아도스 | | |
| Ashenzari | 아셴자리 | | |
| Dithmenos | 디스메노스 | | |
| Gozag Ym Sagoz | 고자그 임 사고즈 | | 약칭 고자그 |
| Qazlal Stormbringer | 폭풍을 부르는 카즐랄 | | 약칭 카즐랄 |
| Ru | 루 | | |
| Uskayaw | 우스카야우 | | |
| Hepliaklqana | 헤플리아클카나 | | |
| Wu Jian Council | 우 지안 의회 | | 약칭 우 지안 |
| Ignis | 이그니스 | | |
