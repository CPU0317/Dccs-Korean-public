# 원본 소스 (수정 금지)

`stone_soup-0.35.0/` = Dungeon Crawl Stone Soup 0.35.0 공식 릴리스 패키지 (`stone_soup-0_35_0.zip`, 사용자 제공, 2026-12-19).

- 압축 파일 SHA-256: `062e96681c2758ff5a7706987c419dbf8c344004a7815fe6112b533f08b04100`
- 내용은 압축 해제 그대로이며 한 글자도 수정하지 않았다.
- git 태그 `0.35.0` (crawl/crawl `c5371359`)과 비교: 파일 내용 동일. 차이는 `.gitignore` 부재, 재생성된 `source/prebuilt/levcomp.lex.cc`, 안드로이드 `jni/` 라이브러리 링크가 실제 파일로 포함된 점뿐.
- `contrib/`(SDL2, FreeType, Lua, SQLite 등)가 포함되어 있어 빌드 시 추가 다운로드가 필요 없다.
- 한글화 변경은 `patches/`, `engine/`, `translations/`에만 있고, `scripts/prepare.sh`가 이 원본의 **복사본**에 적용한다.
- 라이선스: GPLv2 이상 (`stone_soup-0.35.0/docs/license/`).
