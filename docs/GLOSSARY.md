# GLOSSARY — 용어집

**담당: ChatGPT.** Claude는 PR 리뷰 코멘트로만 제안한다.

> 현재 내용은 Claude가 만든 **골격과 초안**이다. ChatGPT가 검토·확정하고 이 줄을 지운다.

## 형식 규칙 (검증기가 읽는다)

- 표의 열 순서: `English | 한국어 | 금지 표현 | 비고`
- `금지 표현` 열에 적은 단어가 번역문에 나오면 `tools/validate.py`가 경고(W2)를 낸다. 여러 개는 `,`로 구분.
- 영문 키는 게임 원문 표기(단수형) 그대로.

## 문체

| 구분 | 규칙 | 예 |
|---|---|---|
| 게임 메시지 | 과거/현재 평서체 `~했다`, `~한다` | You hit the orc. → 오크를 공격했다. |
| 설명문 | 평서체 `~이다`, `~한다` | |
| 플레이어 지칭 | 주어 "당신"은 필요할 때만, 대부분 생략 | |
| 질문 프롬프트 | `~하겠습니까?` 허용 (시스템 확인 질문만) | Really quit? → 정말 종료하겠습니까? |
| 조사 | 카탈로그에선 `{0:을}` 사용, 병기 금지 | |

## 핵심 용어 (초안)

| English | 한국어 | 금지 표현 | 비고 |
|---|---|---|---|
| you | 당신 | 그대 | 생략 우선. "너"는 수동 검토 |
| Orb of Zot | 조트의 오브 | 조트의 구슬 | |
| rune | 룬 | | |
| Dungeon | 던전 | | 지역 이름 |
| god | 신 | | |
| piety | 신앙심 | | |
| worship | 숭배 | | |
| skill | 기술 | 스킬 | |
| spell | 주문 | 스펠 | |
| ability | 능력 | 어빌리티 | |
| mutation | 변이 | 뮤테이션 | |
| willpower | 의지력 | | 구 magic resistance |
| health / HP | 체력 | 히트포인트 | life force는 생명력 |
| magic / MP | 마력 | 매직포인트 | |
| Armour Class (AC) | 방어도 | | 약어 AC 병기 허용 |
| Evasion (EV) | 회피 | | |
| Shield (SH) | 방패 | | |
| experience level (XL) | 경험 레벨 | | |
| stealth | 은신 | | |
| potion | 물약 | 포션 | |
| scroll | 두루마리 | 스크롤 | |
| wand | 마법봉 | 완드 | |
| ring | 반지 | | |
| amulet | 목걸이 | 아뮬렛 | |
| staff | 지팡이 | | 무기 quarterstaff와 구분 |
| artefact | 아티팩트 | | |
| unrandart | 고유 아티팩트 | | |
| corpse | 시체 | | |
| stairs (down/up) | 내려가는/올라가는 계단 | | |
| altar | 제단 | | |
| portal | 차원문 | 포탈 | |
| Abyss | 심연 | 어비스 | |
| Pandemonium | 판데모니움 | | |
| Zot | 조트 | | |
| orc | 오크 | | |
| goblin | 고블린 | | |
| demon | 악마 | | |
| undead | 언데드 | | |
| hydra | 히드라 | | |
| brand (weapon) | 속성 | 브랜드 | |
| ego (armour) | 속성 | 에고 | |
| autoexplore | 자동 탐색 | | |
| travel | 이동 | | 자동 이동 |
