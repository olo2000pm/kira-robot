# SPDX-FileCopyrightText: 2026-2027 olo2000pm
# SPDX-License-Identifier: GPL-3.0-or-later
# Dodatkowe zezwolenie dla bibliotek Espressif: LICENCJE.md
# Tworzy robot_kira/zegar_obrazy.h (cyfry i nazwy dni/miesiecy, 4 bity na piksel). Kroj: Montserrat Bold, licencja SIL OFL 1.1.
# Uzycie: python -I czcionka_zegara.py Montserrat-Bold.ttf robot_kira/zegar_obrazy.h
import sys
from PIL import Image, ImageDraw, ImageFont
ttf, wy = sys.argv[1], sys.argv[2]
out = ["// Wygenerowane przez narzedzia/czcionka_zegara.py. Kroj Montserrat Bold (SIL OFL 1.1). 4 bity na piksel.", "#pragma once",
       "struct ZObraz { uint8_t w, h; const uint8_t* d; };"]
def rozmiar(wys):
    s = 10
    while True:
        b = ImageFont.truetype(ttf, s + 1).getbbox("0")
        if b[3] - b[1] > wys: return ImageFont.truetype(ttf, s)
        s += 1
def dane(im, nazwa):
    w, h = im.size; p = im.load(); d = []
    for y in range(h):
        for x in range(0, w, 2):
            a = (p[x, y] + 8) // 17; b = (p[x + 1, y] + 8) // 17 if x + 1 < w else 0
            d.append(a << 4 | b)
    out.append("static const uint8_t %s[] = {%s};" % (nazwa, ",".join(map(str, d))))
    return "{%d,%d,%s}" % (w, h, nazwa)
def cyfry(wys, nazwa):
    f = rozmiar(wys); bb = [f.getbbox(c) for c in "0123456789"]
    t = min(b[1] for b in bb); h = max(b[3] for b in bb) - t; w = max(b[2] - b[0] for b in bb); r = []
    for i, b in enumerate(bb):
        im = Image.new("L", (w, h)); ImageDraw.Draw(im).text(((w - (b[2] - b[0])) // 2 - b[0], -t), str(i), 255, f); r.append(dane(im, "%s_%d" % (nazwa, i)))
    out.append("static const ZObraz %s[10] = {%s};" % (nazwa, ",".join(r))); print(nazwa, w, h)
def slowa(lista, nazwa, roz):
    f = ImageFont.truetype(ttf, roz); a = f.getbbox("dłź")[1]; h = f.getbbox("pg")[3] - a; r = []
    for i, s in enumerate(lista):
        assert all(f.getmask(c).getbbox() for c in s), s
        b = f.getbbox(s); im = Image.new("L", (b[2] - b[0], h)); ImageDraw.Draw(im).text((-b[0], -a), s, 255, f); r.append(dane(im, "%s_%d" % (nazwa, i))); print(s, im.size)
    out.append("static const ZObraz %s[%d] = {%s};" % (nazwa, len(lista), ",".join(r)))
cyfry(100, "Z_DUZE"); cyfry(58, "Z_DZIEN")
slowa("niedziela poniedziałek wtorek środa czwartek piątek sobota".split(), "Z_TYG", 27)
slowa("stycznia lutego marca kwietnia maja czerwca lipca sierpnia września października listopada grudnia".split(), "Z_MIES", 27)
open(wy, "w", encoding="utf-8", newline="\n").write("\n".join(out) + "\n")
