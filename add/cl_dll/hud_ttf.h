/*
hud_ttf.h - 게임 중 글자를 메뉴 모듈의 TTF 글꼴(본고딕)로 그리는 출력 계층
Copyright (C) 2026 cs16-client Korean localization

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

엔진 글꼴은 cp1251/cp1252 한 바이트 글자만 그릴 수 있어서 한글이 '?'로 나온다.
여기서는 클라이언트의 모든 HUD 글자 출력(DrawHudString·DrawConsoleString 계열,
화면 메시지, 중앙 메시지, 알림 줄)을 메뉴 모듈의 글꼴 관리자로 돌려 UTF-8 그대로 그린다.
좌표·폭·높이는 모두 HUD 가상 좌표(ScreenWidth/ScreenHeight) 단위로 주고받는다.
*/
#pragma once
#ifndef HUD_TTF_H
#define HUD_TTF_H

void HudTTF_Init( void );         // 설정값 등록
void HudTTF_VidInit( void );      // 해상도가 바뀌면 글꼴 다시 만들기
bool HudTTF_Active( void );       // TTF 출력이 켜져 있고 글꼴이 준비되었는가

// 글자 한 개(코드포인트)를 그리고 가상 좌표 기준 진행 폭을 돌려준다
int  HudTTF_DrawChar( int x, int y, int codepoint, int r, int g, int b, int a = 255 );
int  HudTTF_CharWidth( int codepoint );
int  HudTTF_LineHeight( void );

// \y \r \w \d \R 이스케이프와 ^숫자 색 코드를 원본과 같은 규칙으로 해석한다
int  HudTTF_DrawString( int x, int y, int iMaxX, const char *str, int r, int g, int b );
int  HudTTF_DrawStringReverse( int x, int y, int iMinX, const char *str, int r, int g, int b );
int  HudTTF_StringLen( const char *str );

// 엔진의 중앙 메시지·알림 줄(콘솔 글꼴) 대체
void HudTTF_CenterPrint( const char *str );
void HudTTF_NotifyPrint( const char *str );
void HudTTF_DrawOverlay( float flTime );

// UTF-8 한 글자를 읽어 코드포인트를 돌려주고 포인터를 다음 글자로 옮긴다
// (잘못된 UTF-8이면 한 바이트를 Latin-1 글자로 취급)
int  HudTTF_NextCodepoint( const char **pstr );

#endif // HUD_TTF_H
