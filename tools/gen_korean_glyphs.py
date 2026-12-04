# korean_glyphs.h 생성기 (cs16-client 한국어판)
# - table_hangul_ksx1001: KS X 1001 상용 한글 2,350자 (EUC-KR 0xB0A1~0xC8FE)
# - table_korean_symbols: 번역문에 쓰는 기호 29자
# - table_hangul_menu: 메뉴 흐림·큰 글꼴용, 번역 파일에 쓰인 음절(data/menu_hangul.txt)
# 사용법: python3 gen_korean_glyphs.py <menu_hangul.txt> <출력 korean_glyphs.h>
import sys

def ksx1001():
    out = []
    for hi in range(0xB0, 0xC9):
        for lo in range(0xA1, 0xFF):
            ch = bytes([hi, lo]).decode('euc_kr')
            out.append(ord(ch))
    return out

SYMBOLS = [0x00B7, 0x2013, 0x2014, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2026, 0x203B,
           0x2103, 0x2122, 0x2190, 0x2191, 0x2192, 0x2193, 0x25A0, 0x25A1, 0x25B2, 0x25B3,
           0x25BC, 0x25BD, 0x25C6, 0x25C7, 0x25CB, 0x25CE, 0x25CF, 0x2605, 0x2606]

def table(name, values, comment):
    rows = ',\n'.join('\t' + ', '.join('0x%04X' % v for v in values[i:i + 12]) for i in range(0, len(values), 12))
    return '// %s\nstatic const uint32_t %s[%d] =\n{\n%s\n};\n\n' % (comment, name, len(values), rows)

def main():
    menu_text = open(sys.argv[1], encoding='utf-8').read()
    menu = sorted({ord(c) for c in menu_text if 0xAC00 <= ord(c) <= 0xD7A3})
    ks = ksx1001()
    assert len(ks) == 2350, len(ks)
    assert all(c in set(ks) for c in menu), 'menu syllable outside KS X 1001'
    h = ['// 한글 글리프 표 — KS X 1001 상용 한글 2,350자와 자주 쓰는 기호 (cs16-client 한국어화)\n',
         '#pragma once\n#ifndef KOREAN_GLYPHS_H\n#define KOREAN_GLYPHS_H\n#include <stdint.h>\n\n',
         table('table_hangul_ksx1001', ks, 'KS X 1001 상용 한글 2,350자'),
         table('table_korean_symbols', SYMBOLS, '기호'),
         table('table_hangul_menu', menu, '메뉴 흐림·큰 글꼴용: 번역 파일에 쓰인 음절 %d자' % len(menu)),
         '#endif // KOREAN_GLYPHS_H\n']
    open(sys.argv[2], 'w', encoding='utf-8', newline='\n').write(''.join(h))
    print('ksx1001', len(ks), 'symbols', len(SYMBOLS), 'menu', len(menu))

main()
