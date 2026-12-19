# TASKS — 작업 현황

개발자: Claude (단독). 진척 수치는 `reports/PROGRESS.md`(작업마다 기록)와 `reports/COVERAGE.md`(파일별) 참조.

## 완료
- [x] 기반: 0.35.0 원문·2014 기준 원문 고정, 커버리지·검증·정규화 도구, 기존 ko 데이터 정규화(고아 키 256개 격리)
- [x] 원본 0.35.0 공식 릴리스 소스 등록 (`upstream/stone_soup-0.35.0/`, 무수정)
- [x] 한글 출력 엔진: 카탈로그·패턴·조사 자동 선택, 출력 훅, 기본 언어 ko, CJK 폰트 폭 패치, 나눔고딕코딩
- [x] CI: 검증·단위 테스트·콘솔 빌드+게임 내 테스트·APK 빌드·develop 자동 병합
- [x] 원문 추출: 메시지 2,960키, 명사 1,548개, 전투 동사 121·문장 54
- [x] 조합형 전투 메시지 — 데이터 방식 해결 (#12)
- [x] **#3 용어집 확정** (기술 29·종족 28·직업 28·지역 37·신 26 등)
- [x] **#4~#6 명사 표 1,548개 번역·검수** (몬스터 684·아이템 249·지형 173·주문 413·신 29)
- [x] **2014 구 번역 전수 재검수·재번역** (PR #18·#20·#21·이번 PR): descript 961개를 0.35.0 원문과 대조해 다시 번역
  - 인용문 방침(사용자 결정, 2026-12-19): 노래 가사는 번역하지 않고 원문 그대로 인용. 1929년 이후 저작물·현대 번역본 인용문도 원문 유지. 목록은 `tools/keep_original.txt`(159개)

## 진행 순서 (남은 작업)
1. [x] #7 설명 DB: 몬스터 `descript/monsters.txt` — 743/743 완료 (구 번역 172개 재검수 포함)
2. [x] #8 설명 DB: 아이템·고유 아티팩트 — `items` 321/321, `unrand` 154/154, `unident` 7/7
3. [x] #9 설명 DB: 주문·능력·신 — `spells` 411/411, `ability` 156/156, `gods` 82/82
4. [x] 전투: `strings/verbs-combat.txt` 121/121 → `messages-combat-core.txt` 54/54
5. [x] #10 첫 화면·이동 메시지 — `messages-ui` 219/219, `messages-travel` 254/254 (+엔진: 소유격 "X's" → "X의")
6. [ ] #11 나머지 메시지·설명·대사
   - [x] 설명 DB 전부 (`status`·`monstatus`·`mutations`·`features`·`hints`·`quotes`·`egos`·`clouds`·`branches`·`skills`·`cards`·`passives`·`commands`·`species`·`backgrounds`·`tutorial`) — PR #32~#36
   - [x] 메시지 대부분 — `messages` 210/216·`messages-items` 191/193·`messages-combat` 335/410·`messages-player` 487/549·`messages-monsters` 320/343·`messages-religion` 302/322·`messages-spells` 412/454 (너무 일반적인 키는 의도적으로 비움)
   - [ ] 대사·도움말 DB(`database/*`, 약 2,100항목). 엔진은 준비됨: 한국어 대사 안에 들어간 영어 이름(`@The_monster@`)을 명사 표로 바꾸고 `{이}`·`{을}` 같은 조사 표시를 처리한다(`localise_mixed`)
7. [ ] UI 문자열 훅: 메뉴 제목·프롬프트·상태창·캐릭터 생성 화면 (`menu.cc`, `output.cc`, `newgame.cc`)
8. [ ] 아이템·몬스터 이름 조합 한글화 (`item-name.cc`: "+2 단검", 복수형 등)
9. [ ] 영문 잔존 자동 탐지 (게임 메시지 덤프 기반)
   - 알려진 잔존: 지역 이름("Orcish Mines" 등 명사 표 없음), 복수형 명사("altars"), on/off 같은 영어 조각 빈칸
10. [ ] APK 실기기 확인, 폰트 크기 조정, 서명 릴리스 빌드 → 사용자 승인 후 main
