# AGENTS.md — DCSS-Korean 개발 규칙

Dungeon Crawl Stone Soup **0.35.0** 안드로이드판 100% 한글화 프로젝트.

- **개발자: Claude (단독)** — 번역, 검수, 용어집, 데이터 통합, 엔진, 한글 출력, APK 빌드 전부 (2026-12-19 사용자 지시로 전환)
- **사용자** — main 병합·정식 배포 승인
- ChatGPT는 2026-12-19부로 프로젝트에서 제외되었다.

매 작업 시작 전에 이 문서를 읽는다.

---

## 1. 절대 규칙

1. **게임 시스템·밸런스 변경 금지.** 수치, 확률, 판정, 아이템/몬스터/주문 데이터, 저장 형식, 게임 로직은 건드리지 않는다. 바꾸는 것은 *플레이어에게 보이는 텍스트*와 *그 텍스트를 표시하는 코드*뿐이다.
2. **엔진 로직은 영어 원문을 본다.** 번역은 표시 직전에만 적용한다(`engine/l10n.cc`). 옵션 매칭(force_more, mute), Lua 훅, 세이브, 점수 파일은 영문 그대로 유지한다.
3. **목표: 사용자에게 표시되는 모든 텍스트 100% 한글.** 고유명사 일부·기호(`@`, `%s` 등)·키 이름만 예외.
4. **main 병합과 정식 배포는 사용자 승인 필요.** develop까지만 자동 병합한다.
5. **다른 저장소(Cinema Studio 등)는 절대 건드리지 않는다.**
6. 비밀번호·토큰·서명 키를 저장소에 커밋하지 않는다.
7. **데이터 교체가 우선.** 번역은 먼저 데이터 파일(`translations/ko/**`)로 해결한다. 데이터로 해결되지 않는 부분
   (C++에 박힌 문자열, 조각을 이어 붙인 문장, 폰트·폭 처리)만 `patches/`·`engine/`으로 소스를 수정하며,
   PR 본문에 "데이터로 해결 불가한 이유"를 적는다.
8. **원본 소스 `upstream/stone_soup-0.35.0/`은 절대 수정하지 않는다.**

### 사용자 위임 사항
- (2026-12-19) 저장소 운영에 필요한 설정 변경(기본 브랜치 등)은 사용자에게 다시 묻지 않고 진행한다.
  단, main 병합·정식 배포·원본 소스 기준 변경은 여전히 사용자 승인 필요.

## 2. 디렉터리

| 경로 | 내용 | 수정 방법 |
|---|---|---|
| `translations/ko/descript/**` | 설명 DB 번역 (게임의 `dat/descript/ko` 를 통째로 교체) | 직접 |
| `translations/ko/database/**` | 대사·FAQ·도움말·아티팩트 이름 | 직접 |
| `translations/ko/strings/**` | 메시지 카탈로그·명사 표·동사 표 | 직접 |
| `translations/ko/_orphans/**` | 0.35.0에 없는 옛 키 보관소 (게임 미사용) | 도구 생성 |
| `docs/GLOSSARY.md` | 용어집 (번역의 기준) | 직접 |
| `engine/**`, `patches/**` | 한글 출력 엔진, 원본 대비 패치 | 직접 |
| `tools/**`, `scripts/**`, `.github/**` | 추출·검증·빌드·CI | 직접 |
| `fonts/**` | 한글 폰트 (OFL) | 직접 |
| `upstream/**` | 원본 0.35.0 소스 | **수정 금지** |
| `reference/**`, `reports/**` | 원문·리포트 | **도구로만 재생성** |

## 3. 브랜치·PR·병합

```
main      ← 사용자 승인으로만 병합 (정식 릴리스)
develop   ← 기본 브랜치. 자기 검수 + CI 통과 시 자동 병합
claude/<주제>   작업 브랜치
```

1. **작업 전**: `develop` 최신화, 열린 PR 확인.
2. 작업 브랜치 → `develop` PR. 제목 접두어 `[Claude]`, 라벨 `author:claude`.
3. **자기 검수** (아래 체크리스트) 후 `approved:claude` 라벨을 붙인다.
4. **자동 병합 조건** (`.github/workflows/ci.yml`의 `automerge` 작업):
   `author:claude` + `approved:claude` + CI(`validate`, `engine-tests`, `console-build`) 통과 + `do-not-merge` 없음.
5. develop 병합 시 APK가 자동 빌드된다 (Actions → *Android APK* → Artifacts).
6. `develop → main` PR은 사용자가 승인·병합한다.

### 자기 검수 체크리스트 (`approved:claude` 전에 모두 확인)
- [ ] `python3 tools/normalize.py` 변경 없음, `python3 tools/validate.py` 오류 0
- [ ] 새로 쓴 번역에 `#ko-verified: 0.35.0` 마커 (검수 완료 표시)
- [ ] 용어집과 일치 (같은 영문 → 같은 한글)
- [ ] 표본 검수: 파일마다 무작위 20개 이상을 원문과 대조해 의미·문체·조사 확인
- [ ] 엔진 변경 시 단위 테스트·게임 내 테스트 통과
- [ ] `python3 tools/progress.py --record "<작업 이름>"` 로 진척 기록

## 4. 번역 형식

### 4.1 설명 DB (`translations/ko/descript`, `database`)
- 원문: `reference/en/<descript|database>/<파일>.txt` (0.35.0)
- 형식은 엔진과 동일: `%%%%` 구분, 첫 줄이 키(영문 그대로), 빈 줄 뒤 본문.
- 할 일 목록: `reports/worklist/<section>__<파일>.txt` (`missing` / `stale` / `untranslated`).
- 새로 번역·재번역한 항목에는 키 바로 위에 마커:
  ```
  %%%%
  #ko-verified: 0.35.0
  Fighting

  전투 기술은 ...
  ```
- `{{ ... }}` Lua 블록은 구조를 유지하고 따옴표 안 문자열만 번역한다.
- `<lightred>`, `@The_monster@`, `$cmd[...]` 같은 토큰은 개수·이름 그대로 유지한다.

### 4.2 메시지 카탈로그 (`translations/ko/strings`)
- 원문 키: `reference/en/strings/messages-<주제>.txt` (C++ 소스에서 자동 추출).
- 같은 파일명으로 `translations/ko/strings/`에 두고 값만 한국어로.
  ```
  %%%%
  #ko-verified: 0.35.0
  You hit {0}.

  {0:을} 공격했다.
  ```
- `{N}`: 원문의 N번째 빈칸. 순서는 한국어 어순에 맞게 바꿔도 된다.
- `{N:을}` `{N:이}` `{N:은}` `{N:과}` `{N:으로}` `{N:아}` `{N:이나}` `{N:이다}` `{N:이라}` 등:
  엔진이 받침을 보고 을/를, 이/가 … 를 자동 선택한다. **"을(를)" 같은 병기 금지.**
- **명사 표** `nouns-<분류>.txt`: 키 = 영문 소문자 명사(관사 제외), 값 = 한국어 이름만(조사 없이).
- **전투 메시지** (`messages-combat-core.txt` + `verbs-combat.txt`):
  - 키의 `{N:verb}` 칸은 동사 표(`verbs*.txt`)에 있는 단어만 맞는다.
  - 동사 번역에는 **목적어 조사를 포함**한다: `bites` → `{을} 물었다`, `releases spores at` → `에게 포자를 뿜었다`.
  - 템플릿은 목적어 바로 뒤에 동사를 붙인다: `You {0:verb} {1}.` → `{1}{0}.`
  - 끝의 `!`/`!!`/`!!!`(피해 강도)는 엔진이 자동 처리하므로 `.`로 끝나는 키만 번역한다.
- **너무 일반적인 키는 번역하지 않는다.** `You {0} {1}.`, `{0} {1} with {2}{3}`처럼 고정 문구가 짧아
  다른 메시지까지 잡아먹는 키는 비워 둔다(엔진은 고정 문구가 긴 키를 먼저 쓰지만, 짧은 키는 엉뚱한 문장에 맞는다).
- 소스가 영어 조각(복수 `s`, `is/are`, `up/down` 등)을 넣는 빈칸은 번역문에서 빼도 된다. 이때
  `tools/token_waivers.txt`에 `<section>/<file>:<소문자 키>`를 추가한다.
- 엔진 매칭 규칙: 빈칸은 비어 있을 수 없다. 맨 앞 빈칸 뒤에 공백 하나와 다른 빈칸이 오거나(`{0} {1} ...`),
  두 빈칸이 붙어 있으면(`{2}{3}`) 앞 빈칸을 가장 길게 잡는다. 나머지는 가장 짧게 잡는다.

### 4.3 품질 기준
- 문체: 메시지는 `~했다/~한다` 평서체, 설명문은 `~이다` 평서체. 시스템 확인 질문만 `~하겠습니까?`.
- 용어는 `docs/GLOSSARY.md`가 우선. 새 용어는 같은 PR에서 용어집에 추가한다.

## 5. 엔진·빌드

- 원본: `upstream/stone_soup-0.35.0/` (공식 0.35.0 릴리스, 사용자 제공, 무수정, SHA-256은 `upstream.lock`).
- 엔진 수정은 `patches/*.patch` + `engine/` 신규 파일로만. 모든 변경 지점에 `DCSS-Korean` 주석.
- 빌드 트리 조립: `scripts/prepare.sh` → 원본 복사, 패치, 번역·폰트 복사(기존 `dat/descript/ko` 교체).
- 테스트: `engine/tests/`(단위), 콘솔 빌드 + 게임 내 테스트, APK 빌드(GitHub Actions).

## 6. 진척 기록 (매 작업 완료 후 필수)

`python3 tools/progress.py --record "<작업 이름>"` → `reports/PROGRESS.md`에 한 줄 추가.

- **번역률**: 0.35.0 대상 항목 중 한국어 번역이 있는 비율 (2014년 구 번역 포함)
- **검수율**: `#ko-verified: 0.35.0` 마커가 붙은(0.35.0 원문과 대조 완료) 비율
- **남은 작업량**: 번역 없는 항목 수 + 검수 안 된 항목 수, 남은 영문 단어 수

## 7. 커밋 메시지

`<영역>: <요약>` 형식, 한국어. 예) `strings/nouns: 몬스터 이름 684개 번역`, `engine: 조사 자동 선택에 이라고/라고 추가`.
