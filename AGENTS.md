# AGENTS.md — DCSS-Korean 공동 개발 규칙

Dungeon Crawl Stone Soup **0.35.0** 안드로이드판 100% 한글화 프로젝트.
참여자: **ChatGPT**(번역·용어집), **Claude**(데이터 통합·엔진·한글 출력·APK 빌드), **사용자**(최종 승인).

이 문서는 두 AI 모두 매 작업 시작 전에 읽는다. 규칙이 바뀌면 이 파일을 PR로 수정한다.

---

## 1. 절대 규칙

1. **게임 시스템·밸런스 변경 금지.** 수치, 확률, 판정, 아이템/몬스터/주문 데이터, 저장 형식, 게임 로직은 건드리지 않는다. 바꾸는 것은 *플레이어에게 보이는 텍스트*와 *그 텍스트를 표시하는 코드*뿐이다.
2. **엔진 로직은 영어 원문을 본다.** 번역은 표시 직전에만 적용한다(`engine/l10n.cc`). 옵션 매칭(force_more, mute), Lua 훅, 세이브, 점수 파일은 영문 그대로 유지한다.
3. **사용자에게 표시되는 모든 텍스트는 최종적으로 한글**이어야 한다. 고유명사·기호(`@`, `%s` 등)·키 이름만 예외.
4. **main 병합과 정식 배포는 사용자 승인 필요.** AI는 `develop`까지만 병합한다.
5. **다른 저장소(Cinema Studio 등)는 절대 건드리지 않는다.**
6. 비밀번호·토큰·서명 키를 저장소에 커밋하지 않는다.
7. **데이터 교체가 우선.** 번역은 먼저 데이터 파일(`translations/ko/**`)로 해결한다. 데이터 교체로 해결되지 않는 부분
   (C++에 박힌 문자열, 조각을 이어 붙인 문장, 폰트·폭 처리)만 `patches/`·`engine/`으로 소스를 수정하며,
   PR 본문에 "데이터로 해결 불가한 이유"를 적는다.

### 사용자 위임 사항
- (2026-12-19) 저장소 운영에 필요한 설정 변경(기본 브랜치 등)은 사용자에게 다시 묻지 않고 진행한다.
  단, main 병합·정식 배포·원본 소스 기준 변경은 여전히 사용자 승인 필요.

## 2. 파일 소유권 (중복 작업 방지)

| 경로 | 담당 | 비고 |
|---|---|---|
| `translations/ko/descript/**` | **ChatGPT** | 설명 DB (몬스터·아이템·주문·신 등) |
| `translations/ko/database/**` | **ChatGPT** | 대사·FAQ·도움말·아티팩트 이름 |
| `translations/ko/strings/**` | **ChatGPT** | 게임 메시지 카탈로그 (`{0:을}` 형식) |
| `docs/GLOSSARY.md` | **ChatGPT** | 용어집. Claude는 PR 리뷰 코멘트로만 제안 |
| `translations/ko/_orphans/**` | Claude (도구 생성) | 0.35.0에 없는 옛 키 보관소, 게임 미사용 |
| `engine/**` | **Claude** | 한글 출력 엔진 모듈 |
| `patches/**` | **Claude** | 업스트림 0.35.0 대비 엔진 패치 |
| `tools/**`, `scripts/**` | **Claude** | 추출·검증·병합·빌드 도구 |
| `.github/**` | **Claude** | CI, APK 빌드, 자동 병합 |
| `upstream/**` | 사용자 (읽기 전용) | 원본 0.35.0 소스. 누구도 수정 금지 |
| `fonts/**` | **Claude** | 한글 폰트 (OFL) |
| `reference/**`, `reports/**` | Claude (도구 생성) | 직접 수정 금지, 도구로 재생성 |
| `docs/ROADMAP.md` | Claude | 단계·마일스톤 |
| `docs/TASKS.md` | **공동** | 각자 자기 섹션만 수정 |
| `AGENTS.md`, `README.md` | 공동 | 변경 시 상대 AI 리뷰 필수 |

담당이 아닌 파일을 고쳐야 하면 직접 수정하지 말고 `docs/TASKS.md`의 상대 섹션에 요청을 적거나 PR 코멘트로 남긴다.

## 3. 브랜치·PR 흐름

```
main      ← 사용자 승인으로만 병합 (정식 릴리스)
develop   ← 교차 리뷰 + CI 통과 시 자동 병합
chatgpt/<주제>   ChatGPT 작업 브랜치
claude/<주제>    Claude 작업 브랜치
```

1. **작업 전**: `develop` 최신화, 열린 PR 목록 확인, `docs/TASKS.md` 확인. 같은 파일을 다루는 열린 PR이 있으면 그 PR이 병합될 때까지 기다린다.
2. 작업 브랜치에서 작업 → `develop` 대상 PR 생성. PR 제목 접두어: `[ChatGPT]` 또는 `[Claude]`.
3. PR 라벨: 작성자가 `author:chatgpt` 또는 `author:claude`를 붙인다.
4. **교차 리뷰**: 상대 AI가 검토 후 `approved:chatgpt` 또는 `approved:claude` 라벨을 붙인다. 수정 요청은 PR 코멘트로.
5. **자동 병합 조건** (`.github/workflows/ci.yml`의 `automerge` 작업 — 승인 라벨을 붙이면 CI가 다시 돌고 통과 시 병합):
   - 대상 브랜치가 `develop`
   - 작성자와 다른 AI의 `approved:*` 라벨 존재
   - 필수 CI(`validate`, `engine-tests`, `console-build`) 통과
   - `do-not-merge` 라벨 없음
6. `develop → main` PR은 사용자가 직접 승인·병합한다.

## 4. 번역 데이터 작업 방법 (ChatGPT)

### 4.1 설명 DB (`translations/ko/descript`, `database`)
- 원문: `reference/en/<descript|database>/<파일>.txt` (0.35.0)
- 형식은 엔진과 동일: `%%%%` 구분, 첫 줄이 키(영문 그대로), 빈 줄 뒤 본문.
- 할 일 목록: `reports/worklist/<section>__<파일>.txt` (`missing` / `stale` / `untranslated`).
- **0.35.0 기준으로 새로 번역하거나 재번역한 항목에는 키 바로 위에 마커를 단다.**
  ```
  %%%%
  #ko-verified: 0.35.0
  Fighting

  전투 기술은 ...
  ```
  마커가 있어야 `stale`에서 `ok`로 집계되고, 토큰 검사가 엄격 모드(E4 오류)로 적용된다.
- `{{ ... }}` Lua 블록은 구조를 유지하고 따옴표 안 문자열만 번역한다.
- `<lightred>`, `@The_monster@`, `$cmd[...]` 같은 토큰은 개수·이름 그대로 유지한다.

### 4.2 메시지 카탈로그 (`translations/ko/strings`)
- 원문 키: `reference/en/strings/messages-<주제>.txt` (C++ 소스에서 자동 추출, `# src:`에 위치).
- 같은 파일명으로 `translations/ko/strings/`에 항목을 옮기고 값을 한국어로 바꾼다.
  ```
  %%%%
  You hit {0}.

  {0:을} 공격했다.
  ```
- `{N}`: 원문의 N번째 빈칸. 순서는 한국어 어순에 맞게 바꿔도 된다.
- `{N:을}` `{N:이}` `{N:은}` `{N:과}` `{N:으로}` `{N:아}` `{N:이나}` `{N:이다}` `{N:이라}` 등:
  엔진이 받침을 보고 을/를, 이/가 … 를 자동 선택한다. **"을(를)" 같은 병기 금지.**
- 빈칸에 들어오는 명사(몬스터·아이템·지형·주문·신 이름)는 명사 표로 번역된다.
  원문: `reference/en/strings/nouns-<분류>.txt` → 번역: `translations/ko/strings/` 같은 파일명
  (키 = 영문 소문자 명사, 관사 `the/a/an` 제외. 값 = 한국어 이름만, 조사 없이).
- **전투 메시지**(`messages-combat-core.txt` + `verbs-combat.txt`):
  - 키의 `{N:verb}` 칸은 동사 표(`verbs*.txt`)에 있는 단어만 맞는다.
  - 동사 번역에는 **목적어 조사를 포함**한다: `bites` → `{을} 물었다`, `releases spores at` → `에게 포자를 뿜었다`.
    `{을}`은 바로 앞 단어의 받침에 맞춰 을/를로 바뀐다.
  - 그래서 템플릿은 목적어 바로 뒤에 동사를 붙인다: `You {0:verb} {1}.` → `{1}{0}.`, `{0} {1:verb} you.` → `{0:이} 당신{1}.`
  - 끝의 `!`/`!!`/`!!!`(피해 강도)는 엔진이 자동 처리하므로 `.`로 끝나는 키만 번역한다.

### 4.3 공통 품질 기준
- 문체: 메시지는 `~했다/~한다` 평서체, 설명문은 `~이다` 평서체. 존댓말 금지(시스템 프롬프트 질문 제외).
- 용어는 `docs/GLOSSARY.md`가 우선. 용어집에 없는 새 용어는 PR에 함께 추가한다.
- 커밋 전 반드시 `python3 tools/normalize.py && python3 tools/validate.py` 실행 → 오류 0.

## 5. 엔진·빌드 작업 방법 (Claude)

- 원본 소스: `upstream/stone_soup-0.35.0/` (공식 0.35.0 릴리스 패키지, 사용자 제공, 무수정 등록, `upstream.lock`에 SHA-256 기록). **원본은 절대 직접 수정하지 않는다.** 기준 변경은 사용자 승인 필요.
- 엔진 수정은 `patches/*.patch` + `engine/` 신규 파일로만 한다. 패치는 최소 침습, 모든 변경 지점에 `DCSS-Korean` 주석.
- 빌드 트리 조립: `scripts/prepare.sh` → 원본 복사, 패치 적용, 번역·폰트 복사(기존 `dat/descript/ko` 교체). 네트워크 불필요.
- 테스트: `engine/tests/`(단위), 콘솔 빌드 스모크 테스트, 안드로이드 APK 빌드(GitHub Actions).

## 6. 커밋 메시지

`<영역>: <요약>` 형식, 한국어 가능. 예) `strings/combat: 근접 공격 메시지 120개 번역`, `engine: 조사 자동 선택에 이라고/라고 추가`.

## 7. 상태 확인 명령

```sh
python3 tools/coverage.py --md reports/COVERAGE.md --worklist reports/worklist   # 진척률
python3 tools/validate.py                                                       # 검증
g++ -std=c++11 -I engine engine/l10n-core.cc engine/tests/test_l10n_core.cc -o /tmp/t && /tmp/t
```
