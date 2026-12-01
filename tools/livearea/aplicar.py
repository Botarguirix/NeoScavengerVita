# aplicar.py - eleccion del autor (30-11): A_amanecer = fondo del LiveArea; B_noche = pantalla al pulsar Inicio (pic0).
# Uso (desde la raiz): python tools/livearea/aplicar.py work/livearea_variantes
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
import variaciones as v

def indexado(im, ruta):  # la Vita exige PNG de 8 bits con paleta
    im.convert('RGB').quantize(256, method=Image.MAXCOVERAGE, dither=Image.NONE).save(ruta, optimize=True)

a = Image.open(os.path.join(sys.argv[1], 'A_amanecer.png'))
b = Image.open(os.path.join(sys.argv[1], 'B_noche.png')).convert('RGBA')
logo = v.logo()
b.alpha_composite(logo, (82 + v.CAJA_LOGO[0], 122 + v.CAJA_LOGO[1]))  # logo con su brillo original sobre la noche
b = b.resize((960, 571), Image.LANCZOS).crop((0, 13, 960, 557))
indexado(a, 'port/sce_sys/livearea/contents/bg0.png')
indexado(b, 'port/sce_sys/pic0.png')
