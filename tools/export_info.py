# Writes data/<stage>/info_<lang>.json: the Collection descriptions of every object ({monolist name: text}), in the app's six languages. Same layout as the names (MONONAME.dat, chunk MONOINxx next to MONONAxx).
# Usage: python export_info.py <app dir> <data dir> [stage ...]
import os, sys, json, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dat, tables as T
SRC = sys.argv[1]; OUT = sys.argv[2]; STAGES = sys.argv[3:] or ['S%03d' % i for i in range(1, 22)]
LANGS = {'en': 'English', 'fr': 'French', 'de': 'German', 'it': 'Italian', 'es': 'Spanish', 'ja': 'Japanese'}
def chunk(d, base, ents, name):
    e = [e for e in ents if e[1] == name]
    return d[base+e[0][2]+4: base+e[0][2]+e[0][3]] if e else None
for st in STAGES:
    if not os.path.exists(f'{SRC}/{st}MLST.dat'): continue
    d, b, e, _ = dat.parse(f'{SRC}/{st}MLST.dat'); mons, _ = T.parse_monolist(chunk(d, b, e, 'MONOLIST'))
    for code, folder in LANGS.items():
        nd, nb, ne, _ = dat.parse(f'{SRC}/{folder}.lproj/MONONAME.dat'); nch = chunk(nd, nb, ne, 'MONOIN%02d' % (int(st[1:]) - 1)); texts = []
        if nch:
            cnt = struct.unpack('>I', nch[4:8])[0]; pool = 8 + 8 * cnt
            for k in range(cnt):
                off_, ln_ = struct.unpack('>2I', nch[8+8*k: 16+8*k]); texts.append(nch[pool+off_: pool+off_+ln_].decode('utf-8', 'replace').replace('\x00', '').strip())
        out = {m['name']: texts[i] for i, m in enumerate(mons) if i < len(texts) and texts[i]}
        os.makedirs(f'{OUT}/{st}', exist_ok=True)
        with open(f'{OUT}/{st}/info_{code}.json', 'w', encoding='utf-8') as f: json.dump(out, f, ensure_ascii=False, separators=(',', ':'))
        print(st, code, len(out))
