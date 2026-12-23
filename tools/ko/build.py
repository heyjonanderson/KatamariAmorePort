# Builds ko.js, the Korean text of the port: python3 tools/ko/build.py. The original has no Korean. The King's lines and menus are strings.txt (number in STRING.dat | text, / is a new line),
# the port's own texts port.txt, object names and Collection texts items.json (drafts by a local model, names corrected with fix_names.txt). ko.js holds no original text: names and descriptions are found by a hash of the English
import json, os, re
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.join(H, '..', '..'); rd = lambda n: open(os.path.join(H, n), encoding='utf-8').read()
def fnv(s):
    h = 0x811c9dc5
    for b in s.strip().encode('utf-8'): h = ((h ^ b) * 0x01000193) & 0xffffffff
    return format(h, 'x')
en = [s.rstrip('\0') for s in json.load(open(os.path.join(R, 'data/strings_en.json'), encoding='utf-8'))['strings']]
ko = dict(l.split('|', 1) for l in rd('strings.txt').split('\n') if '|' in l); by = {}; out = {}
marks = lambda s: re.findall(r'&|\$|#|F1|\[[A-Z]+\]', s); bad = 0
for n, t in ko.items():
    e = en[int(n)]; m = re.search(r'(?:\n&(?:\n\$?)?|\n\$)+\n?$', e); tail = m.group(0) if m else ''; t = t.replace('//', '\0').replace('/', '\n').replace('\0', '/')
    t += tail
    if marks(t) != marks(e): bad += 1; print('marks', n, repr(e), repr(t))
    by[e] = t
for i, e in enumerate(en):
    if e in by: out[i] = by[e]
print(len(out), 'of', len(en), 'game texts,', bad, 'with other marks'); it = json.loads(rd('items.json')); names = it['names']
for l in rd('fix_names.txt').split('\n'):
    if '=' in l:
        a, b = l.split('=', 1)
        if a not in names: print('no such name', a)
        names[a] = b
tx = {}
for k, v in list(it['info'].items()) + list(names.items()): tx[fnv(k)] = v
port = {int(a): b.replace('/', '\n') for a, b in (l.split('|', 1) for l in rd('port.txt').split('\n') if '|' in l)}; keys = json.loads(rd('port_keys.json')); ui = {}
for i, k in enumerate(keys):
    if k['w'] == 'ui': ui[k['en']] = port[i].replace('\n', '/')
ui['Faster wall climb (about twice as fast)'] = port[165]
for l in rd('pause.txt').split('\n'):
    if '=' in l: k, v = l.split('=', 1); ui[k] = v
easy = [port[i] for i, k in enumerate(keys) if k['w'] == 'easy']; warp = [port[i] for i, k in enumerate(keys) if k['w'] == 'warp']; mode = [port[i] for i, k in enumerate(keys) if k['w'] == 'mode']
def take(sizes): return [[easy.pop(0) for _ in range(n)] for n in sizes]
E = {'story': take([3, 3]), 'timeattack': take([3, 3]), 'extra': take([2, 2])}; assert not easy
W = [{'title': warp[i], 'lines': warp[i + 1:i + 4]} for i in range(0, len(warp), 4)]
K = dict(strings=out, text=tx, ui=ui, easy=E, warp=W, modetext=dict(timeattack=mode[0], eternal=mode[1]), modes=['스토리', '타임 어택', '이터널', '사이즈 맞추기'], yesno=['정말입니까?', '예', '아니요'], trial=['체험 스테이지', '{0}의 짧은 버전입니다. 물건의 배치가 다르며, 2분 동안 최대한 크게 만드세요.'])
open(os.path.join(R, 'ko.js'), 'w', encoding='utf-8').write('// Korean, made by tools/ko/build.py. Loaded by lang.js only when it is chosen. A first version: corrections are welcome\nwindow.KKo = ' + json.dumps(K, ensure_ascii=False, separators=(',', ':')) + ';\n')
