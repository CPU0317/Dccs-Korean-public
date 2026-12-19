# 게임 메시지 카탈로그 (담당: ChatGPT)

- 원문 키: `reference/en/strings/messages-<주제>.txt` (C++ 소스에서 자동 추출)
- 번역: 이 폴더에 **같은 파일명**으로 항목을 옮겨 값만 한국어로 바꾼다.
- 명사 표: `nouns-monsters.txt`, `nouns-items.txt`, `nouns-features.txt`, `nouns-spells.txt`, `nouns-gods.txt`
  (원문 `reference/en/strings/` 같은 파일명. 키 = 영문 소문자 명사, 관사 제외 / 값 = 한국어 이름만)
- 엔진은 이 폴더의 `messages*.txt`, `nouns*.txt`를 모두 읽는다 (파일 분할 자유).
- 형식·조사 규칙: `AGENTS.md` 4.2
