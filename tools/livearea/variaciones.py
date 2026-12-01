# variaciones.py - fondos de LiveArea (840x500) en pixel art a partir del arte propio del autor (port/sce_sys).
# Uso: python tools/livearea/variaciones.py <salida>. No usa nada del juego. Pixel = 3x3; lienzo logico 280x167.
# El centro del LiveArea lo tapa el boton de inicio (280x158): lo importante va arriba-izquierda y a la derecha.
import os, random, sys
from PIL import Image, ImageDraw, ImageFilter

RAIZ = os.path.join(os.path.dirname(__file__), '..', '..')
W, H, S = 280, 167, 3
orig = Image.open(os.path.join(RAIZ, 'tools/livearea/original_bg0.png')).convert('RGB')
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]

def mezcla(a, b, t): return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))

def degradado(img, y0, y1, colores):
    """Degradado vertical con tramado ordenado entre colores planos."""
    px = img.load(); n = len(colores) - 1
    for y in range(max(0, y0), min(img.height, y1)):
        t = (y - y0) / max(1, y1 - y0 - 1) * n; i = min(int(t), n - 1); f = t - i
        for x in range(W):
            px[x, y] = colores[i + 1] if f > (BAYER[y % 4][x % 4] + .5) / 16 else colores[i]

def ruido(seed, esc):
    r = random.Random(seed); g = [[r.random() for _ in range(64)] for _ in range(64)]
    def f(x, y):
        x /= esc[0]; y /= esc[1]; xi, yi = int(x), int(y); fx, fy = x - xi, y - yi
        v = lambda i, j: g[j % 64][i % 64]
        return (v(xi, yi) * (1 - fx) + v(xi + 1, yi) * fx) * (1 - fy) + (v(xi, yi + 1) * (1 - fx) + v(xi + 1, yi + 1) * fx) * fy
    return f

def nubes(img, y0, y1, color, umbral, seed, fuerza=1.0):
    a, b = ruido(seed, (38, 7)), ruido(seed + 1, (12, 3)); px = img.load()
    for y in range(max(0, y0), min(img.height, y1)):
        for x in range(img.width):
            v = a(x, y) * .7 + b(x, y) * .3 - umbral
            if v > 0 and min(1, v * 7) * fuerza > (BAYER[y % 4][x % 4] + .5) / 16:
                px[x, y] = mezcla(px[x, y], color, .75)

def hierba(img, base, alto, colores, seed, densidad=420):
    d = ImageDraw.Draw(img); r = random.Random(seed)
    for capa, col in enumerate(colores):
        y = base + capa * 7
        d.rectangle([0, y + 4, W, H], fill=col)
        for _ in range(densidad):
            x = r.randrange(-4, W + 4); h = r.randrange(3, alto)
            d.line([x, y + 6, x + r.randrange(-3, 4), y + 6 - h], fill=col)

def ciudad(img, cx, base, ancho, alto, color, seed, ventanas=None):
    d = ImageDraw.Draw(img); r = random.Random(seed); x = cx - ancho // 2
    while x < cx + ancho // 2:
        w = r.randrange(4, 11); k = 1 - abs(x - cx) / (ancho / 2 + 1)
        h = max(3, int(alto * k * r.uniform(.45, 1.0)))
        d.rectangle([x, base - h, x + w - 1, base], fill=color)
        for i in range(w):  # techos rotos
            if r.random() < .35: d.line([x + i, base - h - r.randrange(1, 4), x + i, base - h], fill=color)
        if ventanas:
            for vy in range(base - h + 2, base - 1, 3):
                for vx in range(x + 1, x + w - 1, 2):
                    if r.random() < .07: d.point((vx, vy), fill=ventanas)
        x += w + r.randrange(0, 3)

CAJA_LOGO = [0, 0, 0, 0]
logo_listo = []

def logo():
    """Recorta el logotipo del fondo actual: pixeles claros/ambar, mas un contorno oscuro."""
    c = orig.crop((82, 126, 342, 244)); w, h = c.size
    m = Image.new('L', c.size, 0); mp = m.load(); cp = c.load()
    for y in range(h):
        for x in range(w):
            R, G, B = cp[x, y]
            if min(R, G, B) > 175 or (x > 150 and y < 66 and (min(R, G, B) > 135 or (R > 105 and R > B + 28))): mp[x, y] = 255
    # la caja de SCAVENGER lleva letras oscuras dentro: se conserva entera
    caja = m.crop((0, 74, w, h)).getbbox()
    if caja: m.paste(255, (caja[0], caja[1] + 74, caja[2], caja[3] + 74))
    borde = m.filter(ImageFilter.MaxFilter(7))
    out = Image.new('RGBA', c.size, (0, 0, 0, 0))
    out.paste((16, 20, 22, 255), (0, 0), borde); out.paste(c.convert('RGBA'), (0, 0), m)
    CAJA_LOGO[:] = borde.getbbox()
    return out.crop(borde.getbbox())

def terminar(lienzo, con_logo=True, pos=(30, 24)):
    g = lienzo.resize((W * S, H * S), Image.NEAREST).crop((0, 0, 840, 500)).convert('RGBA')
    if con_logo: g.alpha_composite(logo(), pos)
    return g.convert('RGB')

# ---------- A y B: la escena actual, con cielo y suelo dibujados en lugar de las franjas estiradas
def escena_extendida(noche):
    BANDA = (112, 386)  # filas del arte real: se pega a resolucion completa, sin reducirlo
    arte = orig.crop((0, BANDA[0], 840, BANDA[1]))
    top = 36; hm = arte.height // S
    cielo = Image.new('RGB', (W, H))
    alto_color = arte.crop((390, 0, 600, 12)).resize((1, 1), Image.BOX).getpixel((0, 0))
    degradado(cielo, 0, top + 16, [mezcla(alto_color, (10, 14, 22), .75), mezcla(alto_color, (10, 14, 22), .35), alto_color])
    nubes(cielo, 0, top + 12, mezcla(alto_color, (150, 160, 165), .35), .56, 7)
    cv = cielo.resize((W * S, H * S), Image.NEAREST).crop((0, 0, 840, 500))
    m = Image.new('L', (W, hm + 1), 255); mp = m.load()
    for y in range(12):  # borde superior tramado
        for x in range(W): mp[x, y] = 255 if (y + 1) / 13 > (BAYER[y % 4][x % 4] + .5) / 16 else 0
    cv.paste(arte, (0, top * S), m.resize((W * S, (hm + 1) * S), Image.NEAREST).crop((0, 0, 840, arte.height)))
    # suelo: hierba en una capa aparte (magenta = transparente) que tapa el corte inferior del arte
    clave = (255, 0, 255); g = Image.new('RGB', (W, H), clave)
    hierba(g, top + hm - 8, 17, [(88, 78, 36), (58, 52, 28), (34, 33, 22), (18, 20, 16)], 3)
    g = g.resize((W * S, H * S), Image.NEAREST).crop((0, 0, 840, 500))
    mg = Image.new('L', g.size, 0); mg.putdata([0 if q == clave else 255 for q in g.getdata()])
    cv.paste(g, (0, 0), mg)
    if noche:
        px = cv.load()
        for y in range(500):
            for x in range(840):
                R, G, B = px[x, y]; px[x, y] = (int(R * .38), int(G * .46), int(B * .70) + 8)
        r = random.Random(11); d = ImageDraw.Draw(cv)
        punto = lambda x, y, c: d.rectangle([x * S, y * S, x * S + S - 1, y * S + S - 1], fill=c)
        for _ in range(130):
            punto(r.randrange(W), r.randrange(0, 40), r.choice([(190, 205, 235), (120, 140, 180)]))
        luna = Image.new('L', (W, H), 0); dl = ImageDraw.Draw(luna)
        dl.ellipse([196, 12, 212, 28], fill=255); dl.ellipse([201, 9, 218, 25], fill=0)
        cv.paste((214, 222, 232), (0, 0), luna.resize((W * S, H * S), Image.NEAREST).crop((0, 0, 840, 500)))
        for _ in range(45):  # luces lejanas
            punto(r.randrange(144, 188), r.randrange(top + 49, top + 57), (235, 170, 80))
    return cv

# ---------- C: escena nueva, atardecer rojo sobre ruinas
def atardecer_rojo():
    cv = Image.new('RGB', (W, H))
    degradado(cv, 0, 112, [(24, 18, 34), (62, 30, 48), (128, 50, 46), (206, 96, 44), (240, 164, 72)])
    d = ImageDraw.Draw(cv)
    d.ellipse([178, 74, 226, 122], fill=(252, 208, 112))
    for y in range(98, 118, 4): d.rectangle([170, y, 236, y + (y - 94) // 8], fill=(222, 112, 48))
    nubes(cv, 8, 92, (40, 22, 38), .57, 40)
    ciudad(cv, 140, 116, 150, 40, (92, 42, 44), 5)
    ciudad(cv, 60, 126, 130, 56, (52, 28, 36), 9, (224, 138, 60))
    ciudad(cv, 236, 128, 110, 66, (38, 22, 32), 13, (224, 138, 60))
    d.rectangle([0, 112, W, H], fill=(24, 16, 24))
    for x in range(0, W, 23):  # cerca torcida
        d.line([x, 150, x + random.Random(x).randrange(-4, 5), 128], fill=(12, 8, 12), width=2)
    d.line([0, 136, W, 140], fill=(12, 8, 12)); d.line([0, 143, W, 134], fill=(12, 8, 12))
    hierba(cv, 142, 16, [(18, 11, 16), (10, 7, 10)], 8, 380)
    return terminar(cv)

# ---------- D: mapa hexagonal (el juego es por casillas), con iconos dibujados
def mapa_hexagonal():
    cv = Image.new('RGB', (W, H), (16, 22, 22)); d = ImageDraw.Draw(cv); r = random.Random(4)
    tonos = [(30, 44, 38), (38, 52, 42), (28, 42, 46), (46, 50, 38), (22, 30, 30)]
    R, hh = 17, 15
    def arbol(x, y):
        for i in range(3): d.polygon([(x, y - 8 + i * 4), (x - 5, y - 1 + i * 3), (x + 5, y - 1 + i * 3)], fill=(112, 138, 100))
        d.line([x, y + 5, x, y + 8], fill=(112, 138, 100))
    def ruinas(x, y):
        for dx, h in ((-7, 8), (-2, 14), (3, 10)):
            d.rectangle([x + dx, y + 7 - h, x + dx + 3, y + 7], fill=(178, 176, 150))
            d.point((x + dx + 1, y + 9 - h), fill=(40, 48, 44))
    def antena(x, y):
        d.line([x - 5, y + 8, x, y - 6], fill=(178, 176, 150)); d.line([x + 5, y + 8, x, y - 6], fill=(178, 176, 150))
        d.line([x - 3, y + 2, x + 3, y + 2], fill=(178, 176, 150))
        for k in (4, 7): d.arc([x - k, y - 6 - k, x + k, y - 6 + k], 140, 220, fill=(210, 150, 70)); d.arc([x - k, y - 6 - k, x + k, y - 6 + k], -40, 40, fill=(210, 150, 70))
    def fuego(x, y):
        d.polygon([(x, y - 9), (x - 6, y + 2), (x, y + 6), (x + 6, y + 2)], fill=(222, 120, 40))
        d.polygon([(x, y - 3), (x - 3, y + 3), (x, y + 5), (x + 3, y + 3)], fill=(252, 208, 100))
        d.line([x - 8, y + 5, x + 8, y + 10], fill=(110, 78, 48), width=2); d.line([x - 8, y + 10, x + 8, y + 5], fill=(110, 78, 48), width=2)
    centros = []
    for col in range(-1, 13):
        for fil in range(-1, 7):
            x = col * 26; y = fil * 30 + (15 if col % 2 else 0)
            pts = [(x - R, y), (x - R // 2, y - hh), (x + R // 2, y - hh), (x + R, y), (x + R // 2, y + hh), (x - R // 2, y + hh)]
            niebla = min(1.0, max(0.0, ((x - 140) ** 2 / 150 ** 2 + (y - 84) ** 2 / 95 ** 2) - .35))
            d.polygon(pts, fill=mezcla(r.choice(tonos), (8, 11, 12), niebla), outline=mezcla((92, 112, 100), (14, 18, 18), niebla))
            centros.append((x, y, niebla))
    for x, y, n in centros:
        if n < .35 and 0 < x < W and 0 < y < H and all(abs(x - a) > 20 or abs(y - b) > 22 for a, b in ((234, 45), (190, 62), (208, 120))):
            v = r.random()
            if x > 150 and v < .30: arbol(x, y)
            elif x > 150 and v < .45: ruinas(x, y)
            elif y > 110 and v < .35: arbol(x, y)
    antena(234, 45); ruinas(190, 62); fuego(208, 120)
    ruta = [(26, 150), (52, 135), (78, 150), (104, 135), (130, 150), (156, 135), (182, 120), (208, 120)]
    for a, b in zip(ruta, ruta[1:]):
        for k in range(0, 10, 2):
            t = k / 10; d.rectangle([a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[0] + (b[0] - a[0]) * t + 2, a[1] + (b[1] - a[1]) * t + 1], fill=(222, 180, 100))
    return terminar(cv)

if __name__ == '__main__':
    out = sys.argv[1]; os.makedirs(out, exist_ok=True)
    var = {'A_amanecer': escena_extendida(False), 'B_noche': escena_extendida(True),
           'C_atardecer_rojo': atardecer_rojo(), 'D_mapa': mapa_hexagonal()}
    for n, im in var.items(): im.save(os.path.join(out, n + '.png'))
    hoja = Image.new('RGB', (840 * 2 + 30, (500 + 44) * 2 + 10), (235, 235, 235)); d = ImageDraw.Draw(hoja)
    from PIL import ImageFont
    f = ImageFont.load_default(size=30)
    for i, (n, im) in enumerate(var.items()):
        x, y = 10 + (i % 2) * 850, (i // 2) * 544
        d.text((x, y + 6), n.replace('_', '  ').upper(), fill=(0, 0, 0), font=f); hoja.paste(im, (x, y + 44))
    hoja.save(os.path.join(out, 'hoja.png'))
