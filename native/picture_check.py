# Compares pictures from KSCRIPT's shot= with the colours stored in pictures.json: python3 picture_check.py [--write] name=file.rgba ...
# A picture is cut into 24 x 16 fields and each field's average colour is compared, so another graphics card may smooth edges differently.
# HOLES=1 (GitHub's Mac): Apple's software renderer leaves out very large triangles, which are the ground (A262: which ones it drops changes when the picture is mirrored). There only the ball, the pause tab, the clock, and the globe are compared.
import json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); REF = os.path.join(HERE, 'pictures.json'); W, H = 24, 16
SURE = {y * W + x for a, b, c, d in ((10, 14, 8, 12), (10, 14, 0, 1), (22, 24, 0, 2), (22, 24, 14, 16)) for x in range(a, b) for y in range(c, d)}
def fields(p):
    d = open(p, 'rb').read(); n = len(d) // 4; w = round((n * 1.5) ** 0.5); h = n // w; assert w * h == n and w >= 480, (p, n)
    out = []
    for y in range(H):
        for x in range(W):
            s = [0, 0, 0]; k = 0
            for j in range(y * h // H, (y + 1) * h // H, 2):
                for i in range(x * w // W, (x + 1) * w // W, 2):
                    o = (j * w + i) * 4; s[0] += d[o]; s[1] += d[o + 1]; s[2] += d[o + 2]; k += 1
            out += [round(v / k) for v in s]
    return out
def small(p):   # the picture in 72 x 48 dots as text, for a look at a machine that only gives back its log
    d = open(p, 'rb').read(); n = len(d) // 4; w = round((n * 1.5) ** 0.5); h = n // w
    for y in range(48): print('PIC ' + ''.join('%02x%02x%02x' % tuple(d[((y * 2 + 1) * h // 96 * w + (x * 2 + 1) * w // 144) * 4:][:3]) for x in range(72)))
args = [a for a in sys.argv[1:] if a != '--write']; got = {a.split('=')[0]: fields(a.split('=')[1]) for a in args}
if '--write' in sys.argv: json.dump(got, open(REF, 'w'), separators=(',', ':')); print('written', len(got)); sys.exit()
ref = json.load(open(REF)); bad = 0
for n, g in got.items():
    f = [a.split('=')[1] for a in args if a.split('=')[0] == n][0]; holes = os.environ.get('HOLES') and n != 'import'; d = [abs(a - b) for i, (a, b) in enumerate(zip(g, ref[n])) if not holes or i // 3 in SURE]
    far = sum(1 for v in d if v > 24); ok = sum(d) / len(d) < (12 if holes else 3) and far < 12; bad += not ok
    print('ok  ' if ok else 'FAIL', n, 'average difference %.2f of 255, %d of %d values far off' % (sum(d) / len(d), far, len(d)) + (', %d left out' % (len(g) - len(d)) if len(d) < len(g) else ''))
    if not ok: small(f)
sys.exit(bad > 0)
