#!/usr/bin/env python3
"""Fabrique nb/font_prop.h : les polices proportionnelles de NumBase (3 tailles, accents compris), 4 bits par pixel.

Police source : Liberation Sans (licence SIL OFL 1.1 : utilisation, modification et redistribution permises).

  python tools/gen_font_prop.py [dossier des polices Liberation]     (il faut Pillow)
"""
import os
import sys
from PIL import Image, ImageDraw, ImageFont

CHARS = [chr(c) for c in range(32, 127)] + list("àâäçéèêëîïôöùûüÀÂÇÉÈÊÎÔÙµ²³°±×·−…→≈√ΩΔφηωπρ")
# nom, fichier, taille en pixels
FONTS = [("small", "LiberationSans-Regular.ttf", 10), ("body", "LiberationSans-Regular.ttf", 12),
         ("title", "LiberationSans-Bold.ttf", 18)]


def find_dir():
    if len(sys.argv) > 1:
        return sys.argv[1]
    for d in ("/usr/share/fonts/truetype/liberation", "/usr/share/fonts/truetype/liberation2", "C:/Windows/Fonts"):
        if os.path.exists(os.path.join(d, "LiberationSans-Regular.ttf")):
            return d
    sys.exit("gen_font_prop: donne le dossier qui contient LiberationSans-Regular.ttf")


def main():
    d = find_dir()
    here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    out = ["/* Fichier fabrique par tools/gen_font_prop.py : ne pas modifier a la main.",
           " * Police Liberation Sans (licence SIL OFL 1.1), 4 bits par pixel (0 = fond, 15 = encre). */",
           "#ifndef NB_FONT_PROP_H", "#define NB_FONT_PROP_H", "#include <stdint.h>", "",
           "typedef struct { uint16_t code, off; int8_t ox, oy; uint8_t w, h, adv; } nbg_glyph_t;",
           "typedef struct { uint8_t ascent, height, n; const nbg_glyph_t *g; const uint8_t *data; } nbg_font_t;", ""]
    order = sorted(CHARS, key=ord)
    for name, fn, size in FONTS:
        f = ImageFont.truetype(os.path.join(d, fn), size)
        asc, desc = f.getmetrics()
        data, rows = [], []
        for ch in order:
            adv = int(round(f.getlength(ch)))
            im = Image.new("L", (size * 2, size * 3), 0)
            ImageDraw.Draw(im).text((size // 2, size * 2), ch, font=f, fill=255, anchor="ls")
            bb = im.getbbox()
            if not bb:
                rows.append((ord(ch), len(data), 0, 0, 0, 0, adv))
                continue
            x0, y0, x1, y1 = bb
            px = im.crop(bb).tobytes()
            w, h = x1 - x0, y1 - y0
            rows.append((ord(ch), len(data), x0 - size // 2, y0 - size * 2, w, h, adv))
            nib = [(v + 8) // 17 for v in px]
            if len(nib) % 2:
                nib.append(0)
            for i in range(0, len(nib), 2):
                data.append(nib[i] << 4 | nib[i + 1])
        out.append(f"static const nbg_glyph_t NBG_{name.upper()}_G[{len(rows)}] = {{")
        for r in rows:
            out.append("  {%d, %d, %d, %d, %d, %d, %d}," % r)
        out.append("};")
        out.append(f"static const uint8_t NBG_{name.upper()}_D[{len(data)}] = {{")
        for i in range(0, len(data), 24):
            out.append("  " + ", ".join("0x%02X" % b for b in data[i:i + 24]) + ",")
        out.append("};")
        out.append(f"static const nbg_font_t nbg_font_{name} = {{{asc}, {asc + desc}, {len(rows)}, NBG_{name.upper()}_G, NBG_{name.upper()}_D}};")
        out.append("")
    out += ["#endif", ""]
    with open(os.path.join(here, "nb", "font_prop.h"), "w", encoding="ascii") as fh:
        fh.write("\n".join(out))
    print(f"nb/font_prop.h : {len(CHARS)} caracteres, {len(FONTS)} tailles")


if __name__ == "__main__":
    main()
