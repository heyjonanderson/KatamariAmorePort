# Draws the port's icon (our own picture, nothing from the game) for Windows, Mac, and Linux: python3 tools/icon.py
import math, os
from PIL import Image, ImageDraw
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'native'); K = 2048 / 192
def draw(rounded):
    i = Image.new('RGBA', (2048, 2048), (0, 0, 0, 0)); d = ImageDraw.Draw(i); c = lambda x, y, r, f: d.ellipse([(x - r) * K, (y - r) * K, (x + r) * K, (y + r) * K], fill=f)
    if rounded: d.rounded_rectangle([0, 0, 2047, 2047], 2048 * 0.22, fill='#21143f')
    else: d.rectangle([0, 0, 2047, 2047], fill='#21143f')
    for r, f in ((85, '#ff514e'), (80, '#ffa53f'), (75, '#ffe94d'), (70, '#5fdf6c'), (65.5, '#5099fd'), (61, '#b85fff'), (56.5, '#21143f')): c(96, 96, r, f)
    for k in range(9): a = math.radians(k * 40); c(96 + 38 * math.cos(a), 96 + 38 * math.sin(a), 9.5, ('#ffd24a', '#f6f1ff', '#78c9ff')[k % 3])
    c(96, 96, 37.5, '#f6f1ff'); c(96, 96, 20.5, '#ffd24a'); c(96, 96, 10, '#21143f'); return i
s = draw(True); im = lambda n: s.resize((n, n), Image.LANCZOS)
im(256).save(os.path.join(R, 'app.ico'), sizes=[(n, n) for n in (16, 24, 32, 48, 64, 128, 256)])
m = Image.new('RGBA', (1024, 1024), (0, 0, 0, 0)); m.paste(im(824), (100, 100)); m.save(os.path.join(R, 'app.icns'))   # Apple leaves a margin round the picture
im(128).save(os.path.join(R, 'res', 'icon.png'))
