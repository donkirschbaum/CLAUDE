// Fügt alles zu einer einzigen HTML-Datei zusammen, die auch offline per Doppelklick läuft
import fs from 'node:fs'; const r = f => fs.readFileSync (new URL ('../' + f, import.meta.url)); let h = r ('web/app.html').toString();
const put = (k, v) => { h = h.split ('@@' + k + '@@').join (v); }; put ('WASM', r ('web/gratwerk.wasm').toString ('base64')); put ('WERK', r ('presets/werksklaenge.json').toString().replace (/</g, '\\u003c')); put ('CORE', r ('web/core.js').toString()); put ('APP', r ('web/app.js').toString());
fs.mkdirSync (new URL ('../dist', import.meta.url), { recursive: true }); fs.writeFileSync (new URL ('../dist/Gratwerk.html', import.meta.url), h); console.log ('dist/Gratwerk.html', (h.length / 1024).toFixed (0), 'KB');
