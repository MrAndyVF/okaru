# Genera assets/okaru-logo.svg (郁 + OKARU) en vector liso con un degradado que la shell y el greeter
# recolorean con la paleta: python3 tools/okaru-logo-svg.py assets/okaru-logo.svg
# Fuentes (OFL): 郁 de Noto Sans CJK Bold, OKARU de JetBrains Mono ExtraBold.
import sys
from fontTools.ttLib import TTCollection, TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.boundsPen import BoundsPen

CJK = '/usr/share/fonts/noto-cjk/NotoSansCJK-Bold.ttc'
MONO = '/usr/share/fonts/TTF/JetBrainsMonoNerdFont-ExtraBold.ttf'
H = 200.0          # alto del kanji
WORD_CAP = 96.0    # alto de las mayúsculas de OKARU
GAP = 44.0         # separación kanji–palabra
TRACK = 0.06       # espaciado extra entre letras (fracción del alto de mayúsculas)


def cjk_font():
    for font in TTCollection(CJK).fonts:
        if 'Noto Sans CJK JP' in font['name'].getDebugName(1):
            return font
    return TTCollection(CJK).fonts[0]


def glyph_bounds(font, name):
    gs = font.getGlyphSet()
    pen = BoundsPen(gs)
    gs[name].draw(pen)
    return pen.bounds


def draw(font, name, transform):
    gs = font.getGlyphSet()
    pen = SVGPathPen(gs, lambda v: f'{v:.1f}'.rstrip('0').rstrip('.'))
    gs[name].draw(TransformPen(pen, transform))
    return pen.getCommands()


def main(out):
    cjk = cjk_font()
    kanji = cjk.getBestCmap()[ord('郁')]
    x0, y0, x1, y1 = glyph_bounds(cjk, kanji)
    k = H / (y1 - y0)
    # y de fuente hacia arriba → SVG hacia abajo; el kanji llena 0..H
    paths = [draw(cjk, kanji, (k, 0, 0, -k, -x0 * k, y1 * k))]
    x = (x1 - x0) * k + GAP

    mono = TTFont(MONO)
    cmap = mono.getBestCmap()
    cap = mono['OS/2'].sCapHeight
    m = WORD_CAP / cap
    base = (H + WORD_CAP) / 2  # mayúsculas centradas en el alto del kanji
    adv = mono['hmtx'].metrics
    lsb_first = glyph_bounds(mono, cmap[ord('O')])[0]
    x -= lsb_first * m
    for ch in 'OKARU':
        g = cmap[ord(ch)]
        paths.append(draw(mono, g, (m, 0, 0, -m, x, base)))
        x += adv[g][0] * m + TRACK * WORD_CAP
    last = glyph_bounds(mono, cmap[ord('U')])
    width = x - TRACK * WORD_CAP - adv[cmap[ord('U')]][0] * m + last[2] * m

    svg = f'''<?xml version="1.0" encoding="UTF-8"?>
<!-- Logo de OKARU: 郁 + OKARU en vector (tools/okaru-logo-svg.py). Las paradas del degradado las cambian la shell y
     el greeter por los colores de la paleta (primario → terciario). -->
<svg xmlns="http://www.w3.org/2000/svg" width="{width:.1f}" height="{H:.0f}" viewBox="0 0 {width:.1f} {H:.0f}">
  <defs>
    <linearGradient id="okaru" x1="0" y1="0" x2="{width:.1f}" y2="{H:.0f}" gradientUnits="userSpaceOnUse">
      <stop offset="0" stop-color="#7095c8" id="from"/>
      <stop offset="1" stop-color="#c89570" id="to"/>
    </linearGradient>
  </defs>
  <path fill="url(#okaru)" d="{' '.join(paths)}"/>
</svg>
'''
    with open(out, 'w') as f:
        f.write(svg)
    print(f'{out}: {width:.1f}x{H:.0f} (aspecto {width / H:.4f})')


main(sys.argv[1])
