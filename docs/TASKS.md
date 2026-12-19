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

## 진행 순서 (남은 작업)
1. [ ] #7 설명 DB: 몬스터 `descript/monsters.txt` — 재번역 201 + 신규 369
2. [ ] #8 설명 DB: 아이템·고유 아티팩트 (`items`, `unrand`, `unident`)
3. [ ] #9 설명 DB: 주문·능력·신 (`spells`, `ability`, `gods`)
4. [ ] 전투: `strings/verbs-combat.txt`(121) → `messages-combat-core.txt`(54)
5. [ ] #10 첫 화면·이동 메시지 (`messages-ui`, `messages-travel`)
6. [ ] #11 나머지 메시지(`messages-*`), 설명 DB 나머지(status·monstatus·mutations·features·…), 대사·도움말 DB(`database/*`)
7. [ ] UI 문자열 훅: 메뉴 제목·프롬프트·상태창·캐릭터 생성 화면 (`menu.cc`, `output.cc`, `newgame.cc`)
8. [ ] 아이템·몬스터 이름 조합 한글화 (`item-name.cc`: "+2 단검", 복수형 등)
9. [ ] 영문 잔존 자동 탐지 (게임 메시지 덤프 기반)
10. [ ] APK 실기기 확인, 폰트 크기 조정, 서명 릴리스 빌드 → 사용자 승인 후 main
