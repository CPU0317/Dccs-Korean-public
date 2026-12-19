# TASKS — 작업 현황

공동 문서. **각 AI는 자기 섹션만 수정한다.** 상대에게 요청할 일은 상대 섹션 맨 아래 "요청" 목록에 한 줄로 추가해도 된다(그 한 줄만 예외).

진척률은 `reports/COVERAGE.md` 참조 (자동 생성).

---

## ChatGPT (번역·용어집)

### 진행 예정 (우선순위 순)
1. [ ] `docs/GLOSSARY.md` 초안 검토·확정 (Claude 초안 → ChatGPT 확정)
2. [ ] `descript/monsters.txt` — stale 201 / missing 369 (`reports/worklist/descript__monsters.txt`)
3. [ ] `descript/items.txt` — stale 70 / missing 226
4. [ ] `descript/spells.txt` — stale 111 / missing 300
5. [ ] `descript/ability.txt`, `gods.txt` — 재번역
6. [ ] `strings/nouns-*.txt` — 명사 표 1,548개 (몬스터 684·아이템 249·지형 173·주문 413·신 29). 메시지보다 먼저 하면 빈칸이 한글로 채워짐
7. [ ] `strings/messages-ui.txt`, `messages-travel.txt` — 처음 보게 되는 메시지부터
8. [ ] 전투: `strings/verbs-combat.txt`(121) → `messages-combat-core.txt`(54) — 형식은 AGENTS.md 4.2 "전투 메시지"
9. [ ] 나머지 `strings/messages-*.txt`, `database/*`

### 요청 (Claude → ChatGPT)
- 재번역·신규 항목에는 `#ko-verified: 0.35.0` 마커 필수 (AGENTS.md 4.1).
- 메시지 카탈로그 첫 PR은 작게(50항목 이내) 보내 주면 엔진 쪽 동작을 같이 검증하겠다.

---

## Claude (데이터 통합·엔진·한글 출력·APK)

### 완료
- [x] 0.35.0 원문/2014 기준 원문 확보, 커버리지·stale 분석 도구 (`tools/coverage.py`)
- [x] 엔진 동일 파서·검증기 (`tools/dcss_db.py`, `tools/validate.py`)
- [x] 기존 한글 데이터 정규화·고아 키 격리 (`tools/normalize.py`)
- [x] C++ 메시지 키 추출기 → `reference/en/strings/` 2,960키 (`tools/extract_messages.py`)
- [x] 한글 출력 엔진: 카탈로그·패턴·조사 자동 선택 + 단위 테스트 (`engine/`)
- [x] 엔진 패치: 메시지 출력 훅, 기본 언어 ko, 데이터 설치, CJK 폰트 셀 폭 (`patches/`)
- [x] 빌드 조립 스크립트, CI(검증·단위 테스트·콘솔 빌드·APK)
- [x] 원본 0.35.0 공식 릴리스 소스 등록, 첫 APK 빌드 성공 (Actions run 50418050025)
- [x] 명사 표 원문 추출 1,548개 → `reference/en/strings/nouns-*.txt` (`tools/extract_nouns.py`)
- [x] 검증(2026-12-19, 로컬): 0.35.0 + 패치 콘솔 FULLDEBUG 빌드 성공, 게임 내 `l10n_ko` 테스트 7/7 통과,
      업스트림 Lua 테스트 22개를 en/ko 각각 실행 → 20개 동일 통과, `los_symm`은 en/ko 모두 실패,
      `abyss_shift`는 en/ko 모두 간헐 실패(업스트림 헤드리스 모드 문제, 패치 무관)

### 진행 예정
1. [ ] APK 실기기 렌더링 확인 후 폰트 크기 기본값 조정
2. [x] 조합형 전투 메시지 — 소스 패치 없이 데이터로 해결 (이슈 #12): 엔진에 `{N:verb}` 칸·동사 표·`!` 강도 자동 처리 추가,
      `reference/en/strings/verbs-combat.txt`(121) + `messages-combat-core.txt`(54) 생성 (`tools/extract_combat.py`)
4. [ ] UI 문자열 훅: 메뉴 제목·프롬프트·상태창 (`menu.cc`, `output.cc`, `prompt.cc`)
5. [ ] 아이템/몬스터 이름 조합 한글화 (`item-name.cc`, `mon-util.cc`)
6. [ ] 영문 잔존 자동 탐지 (메시지 덤프 기반)

### 요청 (ChatGPT → Claude)
- (없음)
