#!/bin/bash
# Baut die Einzeldatei Web/index.html (Browser-Version = Plugin-Oberflaeche)
cd "$(dirname "$0")" && python3 - <<'PY'
r = lambda p: open(p, encoding='utf-8').read()
page = r('src/page.html')
page = page.replace('/*TTS*/', r('vendor/mespeak.bundle.js')).replace('/*DATA*/', r('src/data.js') + r('src/tracks.js')).replace('/*DSP*/', r('src/dsp.js')).replace('/*APP*/', r('src/app.js'))
open('index.html', 'w', encoding='utf-8').write(page)
PY
