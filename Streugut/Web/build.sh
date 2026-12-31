#!/bin/bash
# Baut Web/index.html als eine einzige Datei.  Braucht: pip install ziglang
set -e; cd "$(dirname "$0")"; ./wasm.sh
python3 - <<'PY'
import base64
b = lambda p: base64.b64encode(open(p, 'rb').read()).decode(); t = lambda p: open(p, encoding='utf-8').read()
js = 'const WASM=Uint8Array.from(atob("' + b('../build-web/core.wasm') + '"),c=>c.charCodeAt(0));\nconst BANKDATA=' + t('bank.json') + ';\n' + t('core.js') + t('recipes.js') + t('app.js')
js = ''.join(c if ord(c) < 128 else '\\u%04x' % ord(c) for c in js); assert '</script' not in js
s = t('page.html'); s = ''.join(c if ord(c) < 128 else '&#%d;' % ord(c) for c in s)
for k, v in {'%%F1%%': b('fonts/barlow-condensed-latin-500-normal.woff2'), '%%F2%%': b('fonts/barlow-condensed-latin-700-normal.woff2'), '%%JS%%': js}.items(): assert s.count(k) == 1, k; s = s.replace(k, v)
open('index.html', 'w', encoding='ascii').write(s); print('index.html', len(s) // 1024, 'KB')
PY
