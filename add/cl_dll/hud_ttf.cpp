/*
hud_ttf.cpp - 게임 중 글자를 메뉴 모듈의 TTF 글꼴(본고딕)로 그리는 출력 계층
Copyright (C) 2026 cs16-client Korean localization

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.
*/

#include "hud.h"
#include "cl_util.h"
#include "draw_util.h"
#include "hud_ttf.h"
#include "cl_dll/IGameMenuExports.h"

#include <string.h>
#include <stdio.h>
#include <math.h>

extern IGameMenuExports *g_pMenu;
extern byte g_color_table[][4];

#define TTF_IsColorString( p ) ( p && *( p ) == '^' && *(( p ) + 1) && *(( p ) + 1) >= '0' && *(( p ) + 1 ) <= '9' )
#define TTF_ColorIndex( c ) ((( c ) - '0' ) & 7 )

static cvar_t *hud_ttf;           // 1: TTF 출력 사용, 0: 엔진 글꼴(원래 동작)
static cvar_t *hud_ttf_size;      // 0: 자동(화면 높이 / 45), 그 외: 실제 픽셀 크기
static cvar_t *hud_ttf_outline;   // 글자 테두리 두께(픽셀), 0이면 테두리 없음
static cvar_t *hud_ttf_weight;    // 글꼴 굵기(500 보통, 700 굵게)
static cvar_t *hud_ttf_notifytime; // 왼쪽 위 알림 줄 유지 시간(초)

static HFont  g_hFont;            // HUD 글자용 글꼴
static int    g_iFontTall;        // 요청한 크기(실제 픽셀)
static int    g_iCellHeight;      // 한 줄 높이(실제 픽셀)
static int    g_iBuiltFor[4];     // 글꼴을 만든 조건(화면 높이, 크기, 테두리, 굵기)
static float  g_flScale = 1.0f;   // 실제 픽셀 / HUD 가상 좌표

// 중앙 메시지(엔진 centerprint 대체)
static char   g_szCenter[1024];
static float  g_flCenterStart = -1.0f;

// 알림 줄(엔진 notify 대체)
#define TTF_NOTIFY_LINES 4
static char   g_szNotify[TTF_NOTIFY_LINES][256];
static float  g_flNotifyTime[TTF_NOTIFY_LINES];
static int    g_iNotifyHead;

int HudTTF_NextCodepoint( const char **pstr )
{
	const unsigned char *s = (const unsigned char *)*pstr;
	int c = s[0];

	if( c < 0x80 )
	{
		*pstr += 1;
		return c;
	}

	int len = 0, cp = 0;
	if(( c & 0xE0 ) == 0xC0 ) { len = 2; cp = c & 0x1F; }
	else if(( c & 0xF0 ) == 0xE0 ) { len = 3; cp = c & 0x0F; }
	else if(( c & 0xF8 ) == 0xF0 ) { len = 4; cp = c & 0x07; }

	if( len )
	{
		int i;
		for( i = 1; i < len; i++ )
		{
			if(( s[i] & 0xC0 ) != 0x80 )
				break;
			cp = ( cp << 6 ) | ( s[i] & 0x3F );
		}

		if( i == len )
		{
			*pstr += len;
			return cp;
		}
	}

	// 잘못된 UTF-8(서버가 바이트 단위로 자른 글자 조각 등): 깨진 글자를 그리지 않고 건너뛴다
	*pstr += 1;
	return 0;
}

static float RealScale( void )
{
	float scale = 1.0f;

	if( ScreenWidth > 0 && TrueWidth > 0 )
		scale = (float)TrueWidth / (float)ScreenWidth;

	return scale > 0.01f ? scale : 1.0f;
}

static int RealScreenHeight( void )
{
	if( TrueHeight > 0 )
		return TrueHeight;
	return ScreenHeight;
}

static void BuildFont( void )
{
	if( !g_pMenu )
		return;

	int screenH = RealScreenHeight();
	int tall = (int)hud_ttf_size->value;
	if( tall <= 0 )
		tall = screenH / 45;
	if( tall < 12 ) tall = 12;
	if( tall > 96 ) tall = 96;

	int outline = (int)hud_ttf_outline->value;
	if( outline < 0 ) outline = 0;
	if( outline > 4 ) outline = 4;

	int weight = (int)hud_ttf_weight->value;
	if( weight <= 0 ) weight = 700;

	CFontBuilder builder( "Tahoma", tall, weight );
	if( outline )
		builder.SetOutlineSize( outline );

	g_hFont = g_pMenu->BuildFont( builder );
	g_iFontTall = tall;

	int w = 0, h = 0;
	if( g_hFont > 0 )
		g_pMenu->GetTextSize( g_hFont, "Ag가", &w, &h );

	g_iCellHeight = h > 0 ? h : tall + 4;

	g_iBuiltFor[0] = screenH;
	g_iBuiltFor[1] = (int)hud_ttf_size->value;
	g_iBuiltFor[2] = outline;
	g_iBuiltFor[3] = weight;
}

static bool EnsureFont( void )
{
	if( !g_pMenu || !hud_ttf || !hud_ttf->value )
		return false;

	g_flScale = RealScale();

	if( g_hFont <= 0
		|| g_iBuiltFor[0] != RealScreenHeight()
		|| g_iBuiltFor[1] != (int)hud_ttf_size->value
		|| g_iBuiltFor[2] != (int)hud_ttf_outline->value
		|| g_iBuiltFor[3] != (int)hud_ttf_weight->value
		|| g_pMenu->GetFontTall( g_hFont ) != g_iFontTall ) // 메뉴가 글꼴을 지우고 다시 만든 경우
	{
		BuildFont();
	}

	return g_hFont > 0;
}

void HudTTF_Init( void )
{
	hud_ttf = CVAR_CREATE( "hud_ttf", "1", FCVAR_ARCHIVE );
	hud_ttf_size = CVAR_CREATE( "hud_ttf_size", "0", FCVAR_ARCHIVE );
	hud_ttf_outline = CVAR_CREATE( "hud_ttf_outline", "2", FCVAR_ARCHIVE );
	hud_ttf_weight = CVAR_CREATE( "hud_ttf_weight", "700", FCVAR_ARCHIVE );
	// 알림 줄 유지 시간: 엔진 con_notifytime 과 따로 둔다(엔진 알림은 한글이 ? 로 나와 autoexec에서 0으로 끈다)
	hud_ttf_notifytime = CVAR_CREATE( "hud_ttf_notifytime", "4", FCVAR_ARCHIVE );
	g_hFont = 0;
}

void HudTTF_VidInit( void )
{
	g_hFont = 0;
	g_flCenterStart = -1.0f;
	g_iNotifyHead = 0;
	memset( g_flNotifyTime, 0, sizeof( g_flNotifyTime ));
	memset( g_szNotify, 0, sizeof( g_szNotify ));
}

bool HudTTF_Active( void )
{
	return EnsureFont();
}

static float CharWidthReal( int codepoint );

static inline int ToVirtual( float real )
{
	return (int)( real / g_flScale + 0.5f );
}

int HudTTF_LineHeight( void )
{
	if( !EnsureFont())
		return 0;
	return ToVirtual( g_iCellHeight );
}

int HudTTF_CharWidth( int codepoint )
{
	if( !EnsureFont())
		return 0;
	return ToVirtual( CharWidthReal( codepoint ));
}

static float CharWidthReal( int codepoint )
{
	if( codepoint < 0x20 ) // 줄바꿈·색 제어문자 등은 폭 없음
		return 0.0f;
	return (float)g_pMenu->GetCharacterWidth( g_hFont, codepoint, 0 );
}

static float DrawCharReal( float xReal, float yReal, int codepoint, int r, int g, int b, int a )
{
	if( codepoint < 0x20 ) // 줄바꿈·색 제어문자 등은 그리지 않음
		return 0.0f;

	if( r < 0 ) r = 0; if( r > 255 ) r = 255;
	if( g < 0 ) g = 0; if( g > 255 ) g = 255;
	if( b < 0 ) b = 0; if( b > 255 ) b = 255;
	if( a < 0 ) a = 0; if( a > 255 ) a = 255;

	unsigned int color = ((unsigned int)a << 24) | ((unsigned int)r << 16) | ((unsigned int)g << 8) | (unsigned int)b;
	return (float)g_pMenu->DrawCharacter( g_hFont, codepoint, (int)( xReal + 0.5f ), (int)( yReal + 0.5f ), 0, color, false );
}

int HudTTF_DrawChar( int x, int y, int codepoint, int r, int g, int b, int a )
{
	if( !EnsureFont())
		return 0;
	float adv = DrawCharReal( x * g_flScale, y * g_flScale, codepoint, r, g, b, a );
	return ToVirtual( adv );
}

// 원본 DrawHudString과 같은 이스케이프 규칙. 반환값: 그린 끝 x(가상 좌표)
int HudTTF_DrawString( int xpos, int ypos, int iMaxX, const char *str, int r, int g, int b )
{
	if( !str || !EnsureFont())
		return xpos;

	float x = xpos * g_flScale;
	const float y = ypos * g_flScale;
	const float maxX = iMaxX * g_flScale;
	const char *p = str;

	while( *p && *p != '\n' )
	{
		if( p[0] == '\\' && p[1] != '\n' && p[1] != 0 )
		{
			switch( p[1] )
			{
			case 'y': DrawUtils::UnpackRGB( r, g, b, RGB_YELLOWISH ); p += 2; continue;
			case 'r': DrawUtils::UnpackRGB( r, g, b, RGB_REDISH ); p += 2; continue;
			case 'w': DrawUtils::UnpackRGB( r, g, b, RGB_WHITE ); p += 2; continue;
			case 'd': DrawUtils::UnpackRGB( r, g, b, RGB_GRAY ); p += 2; continue;
			case 'R':
				return HudTTF_DrawStringReverse( ScreenWidth / 2, ypos, 0, p + 2, r, g, b );
			default:
				p += 1; // 원본과 같이 역슬래시는 버리고 다음 글자를 그린다
				break;
			}
		}
		else if( TTF_IsColorString( p ))
		{
			if( gHUD.hud_colored->value )
			{
				r = g_color_table[TTF_ColorIndex( p[1] )][0];
				g = g_color_table[TTF_ColorIndex( p[1] )][1];
				b = g_color_table[TTF_ColorIndex( p[1] )][2];
			}
			p += 2;
			continue;
		}

		int cp = HudTTF_NextCodepoint( &p );
		float w = CharWidthReal( cp );

		if( x + w > maxX && iMaxX > 0 )
			break;

		x += DrawCharReal( x, y, cp, r, g, b, 255 );
	}

	return ToVirtual( x );
}

struct ttf_char_t
{
	int cp;
	int r, g, b;
};

// 원본 DrawHudStringReverse와 같은 규칙: 오른쪽 끝(xpos)에서 왼쪽으로 채운다
int HudTTF_DrawStringReverse( int xpos, int ypos, int iMinX, const char *str, int r, int g, int b )
{
	if( !str || !EnsureFont())
		return xpos;

	ttf_char_t chars[512];
	int count = 0;
	int curR = r, curG = g, curB = b;
	const char *p = str;
	const float y = ypos * g_flScale;
	const float minX = iMinX * g_flScale;
	float x = xpos * g_flScale;

	while( *p && *p != '\n' )
	{
		if( p[0] == '\\' && p[1] != 0 && p[1] != '\n' )
		{
			switch( p[1] )
			{
			case 'y': DrawUtils::UnpackRGB( curR, curG, curB, RGB_YELLOWISH ); break;
			case 'r': DrawUtils::UnpackRGB( curR, curG, curB, RGB_REDISH ); break;
			case 'w': DrawUtils::UnpackRGB( curR, curG, curB, RGB_WHITE ); break;
			case 'd': DrawUtils::UnpackRGB( curR, curG, curB, RGB_GRAY ); break;
			case 'R':
			{
				// \R 앞까지 모은 글자를 오른쪽 정렬로 그리고, 나머지는 왼쪽부터 그린다
				for( int j = count - 1; j >= 0; j-- )
				{
					float w = CharWidthReal( chars[j].cp );
					if( x - w < minX )
						break;
					x -= w;
					DrawCharReal( x, y, chars[j].cp, chars[j].r, chars[j].g, chars[j].b, 255 );
				}
				return HudTTF_DrawString( iMinX, ypos, xpos, p + 2, curR, curG, curB );
			}
			}
			p += 2;
			continue;
		}
		else if( TTF_IsColorString( p ))
		{
			if( gHUD.hud_colored->value )
			{
				curR = g_color_table[TTF_ColorIndex( p[1] )][0];
				curG = g_color_table[TTF_ColorIndex( p[1] )][1];
				curB = g_color_table[TTF_ColorIndex( p[1] )][2];
			}
			p += 2;
			continue;
		}

		int cp = HudTTF_NextCodepoint( &p );
		if( count < (int)( sizeof( chars ) / sizeof( chars[0] )))
		{
			chars[count].cp = cp;
			chars[count].r = curR;
			chars[count].g = curG;
			chars[count].b = curB;
			count++;
		}
	}

	for( int i = count - 1; i >= 0; i-- )
	{
		float w = CharWidthReal( chars[i].cp );
		if( x - w < minX )
			break;
		x -= w;
		DrawCharReal( x, y, chars[i].cp, chars[i].r, chars[i].g, chars[i].b, 255 );
	}

	return ToVirtual( x );
}

int HudTTF_StringLen( const char *str )
{
	if( !str || !EnsureFont())
		return 0;

	float w = 0.0f;
	const char *p = str;

	while( *p && *p != '\n' )
	{
		if( p[0] == '\\' && p[1] != '\n' && ( p[1] == 'y' || p[1] == 'w' || p[1] == 'd' || p[1] == 'r' || p[1] == 'R' ))
		{
			p += 2;
			continue;
		}

		if( TTF_IsColorString( p ))
		{
			p += 2;
			continue;
		}

		w += CharWidthReal( HudTTF_NextCodepoint( &p ));
	}

	return ToVirtual( w );
}

void HudTTF_CenterPrint( const char *str )
{
	if( !str )
		return;

	strncpy( g_szCenter, str, sizeof( g_szCenter ) - 1 );
	g_szCenter[sizeof( g_szCenter ) - 1] = 0;
	g_flCenterStart = gHUD.m_flTime;
}

void HudTTF_NotifyPrint( const char *str )
{
	if( !str )
		return;

	// 여러 줄이면 줄마다 따로 넣는다
	const char *p = str;
	while( *p )
	{
		const char *end = strchr( p, '\n' );
		size_t len = end ? (size_t)( end - p ) : strlen( p );

		if( len > 0 )
		{
			if( len >= sizeof( g_szNotify[0] ))
				len = sizeof( g_szNotify[0] ) - 1;

			memcpy( g_szNotify[g_iNotifyHead], p, len );
			g_szNotify[g_iNotifyHead][len] = 0;
			g_flNotifyTime[g_iNotifyHead] = gHUD.m_flTime;
			g_iNotifyHead = ( g_iNotifyHead + 1 ) % TTF_NOTIFY_LINES;
		}

		if( !end )
			break;
		p = end + 1;
	}
}

static float CvarOr( const char *name, float def )
{
	cvar_t *cv = gEngfuncs.pfnGetCvarPointer( name );
	return cv ? cv->value : def;
}

void HudTTF_DrawOverlay( float flTime )
{
	if( !EnsureFont())
		return;

	const int lineH = HudTTF_LineHeight();

	// 알림 줄: 왼쪽 위, 엔진 notify와 같은 위치·수명
	float notifyTime = hud_ttf_notifytime ? hud_ttf_notifytime->value : 4.0f;
	int y = 4;
	for( int i = 0; i < TTF_NOTIFY_LINES; i++ )
	{
		int idx = ( g_iNotifyHead + i ) % TTF_NOTIFY_LINES;
		if( !g_szNotify[idx][0] )
			continue;

		float age = flTime - g_flNotifyTime[idx];
		if( age < 0 || age > notifyTime )
		{
			if( age > notifyTime )
				g_szNotify[idx][0] = 0;
			continue;
		}

		HudTTF_DrawString( 8, y, ScreenWidth - 8, g_szNotify[idx], 255, 255, 255 );
		y += lineH;
	}

	// 중앙 메시지: 엔진 centerprint와 같은 위치·유지 시간
	if( g_flCenterStart >= 0.0f )
	{
		float holdTime = CvarOr( "scr_centertime", 2.5f );
		float age = flTime - g_flCenterStart;

		if( age < 0 || age > holdTime )
		{
			g_flCenterStart = -1.0f;
			return;
		}

		int lines = 1;
		for( const char *p = g_szCenter; *p; p++ )
			if( *p == '\n' ) lines++;

		int cy = (int)( ScreenHeight * 0.35f ) - ( lines * lineH ) / 2;
		const char *p = g_szCenter;
		while( *p )
		{
			int len = HudTTF_StringLen( p );
			HudTTF_DrawString(( ScreenWidth - len ) / 2, cy, ScreenWidth, p, 255, 255, 255 );
			cy += lineH;

			const char *end = strchr( p, '\n' );
			if( !end )
				break;
			p = end + 1;
		}
	}
}
