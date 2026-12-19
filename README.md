# DCSS-Korean

Dungeon Crawl Stone Soup **0.35.0** 안드로이드판 100% 한글화 프로젝트 (비공개).

- 게임 시스템·밸런스는 원본 그대로, **보이는 텍스트만** 한국어로 바꾼다.
- 결과물: 안드로이드 설치용 APK (GitHub Actions → *Android APK* 워크플로 → Artifacts).
- 협업 규칙: [`AGENTS.md`](AGENTS.md) · 계획: [`docs/ROADMAP.md`](docs/ROADMAP.md) · 할 일: [`docs/TASKS.md`](docs/TASKS.md) · 용어: [`docs/GLOSSARY.md`](docs/GLOSSARY.md) · 진척: [`reports/COVERAGE.md`](reports/COVERAGE.md)

## 구조

```
translations/ko/descript/   설명 DB 번역 (게임의 dat/descript/ko 를 통째로 교체)
translations/ko/database/   대사·FAQ·도움말 번역 (dat/database/ko)
translations/ko/strings/    게임 메시지 카탈로그 (dat/strings/ko, 신규)
upstream/crawl/             원본 DCSS 0.35.0 소스 (서브모듈, 수정 금지)
reference/en/               0.35.0 영문 원문 (번역 기준, 자동 생성)
engine/                     한글 출력 모듈 (메시지 번역 + 조사 자동 선택)
patches/                    업스트림 0.35.0 패치 (출력 훅, 기본 언어, 폰트 폭)
fonts/                      나눔고딕코딩 (SIL OFL 1.1)
tools/                      추출·정규화·검증·커버리지 도구
scripts/prepare.sh          빌드용 소스 트리 조립
```

## 로컬 빌드 (콘솔판)

```sh
SUBMODULES=console scripts/prepare.sh build/crawl
cd build/crawl/crawl-ref/source
make -j4                # 실행: ./crawl   (영어로 보려면 init 파일에 language = en)
```

## 라이선스

DCSS는 GPLv2+. 번역 데이터도 같은 조건으로 배포한다. 폰트는 SIL Open Font License 1.1 (`fonts/OFL-NanumGothicCoding.txt`).
