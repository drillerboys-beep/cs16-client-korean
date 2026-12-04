# CS 1.6 한국어판 APK 빌드 (개인용)

[FWGS/cs16-client](https://github.com/FWGS/cs16-client)를 정해진 커밋(6a6e96b)으로 받아 한국어 패치를 적용하고
안드로이드 APK를 만듭니다. `main`에 푸시하면 Actions가 빌드해 `korean` 릴리스에 `CS16Client-Korean.apk`를 올립니다.

- `patches/cs16-client.patch` — 게임 중 글자 TTF 출력·번역 조회(cl_dll), 패키지 이름 `su.xash.cs16client.korean`, 고정 키 서명
- `patches/mainui_cpp.patch` — 메뉴 본고딕 한글 출력, 그림 버튼·제목을 번역 글자로 표시
- `add/cl_dll/hud_ttf.*` — 게임 중 글자 TTF 출력 계층
- `tools/gen_korean_glyphs.py`, `data/menu_hangul.txt` — 한글 글리프 표 생성(KS X 1001 2,350자, 메뉴용 음절)
- `sign/korean-sign.jks.b64` — 첫 빌드 때 만들어지는 서명 키(다음 빌드도 같은 키라 덮어 설치 가능)

번역 파일·본고딕 글꼴·봇 채팅은 APK가 아니라 설치 키트가 기기의 `xash/cstrike` 폴더에 넣습니다.
