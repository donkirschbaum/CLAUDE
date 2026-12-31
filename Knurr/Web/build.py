#!/usr/bin/env python3
"""Compiles the engine to WebAssembly and packs everything into one file: Web/index.html
   needs: pip install ziglang"""
import subprocess,sys,base64,pathlib
w=pathlib.Path(__file__).resolve().parent
subprocess.run([sys.executable,'-m','ziglang','c++','-target','wasm32-wasi','-mexec-model=reactor','-O3','-ffast-math','-fno-exceptions','-fno-rtti','-Wl,--export-dynamic','-s','-o',str(w/'knurr.wasm'),str(w/'wasm.cpp')],check=True)
h=(w/'ui.html').read_text()
h=h.replace('/*WORKLET*/',(w/'worklet.js').read_text().replace('\\','\\\\').replace('`','\\`').replace('${','\\${')).replace('/*FONT*/','@font-face{font-family:Familjen;font-weight:400 700;src:url(data:font/woff2;base64,'+base64.b64encode((w/'font.woff2').read_bytes()).decode()+') format("woff2")}').replace('__WASM__',base64.b64encode((w/'knurr.wasm').read_bytes()).decode()).replace('__PRESETS__',(w/'presets.json').read_text().replace('\n',''))
(w/'index.html').write_text(h); print('index.html',len(h)//1024,'KB')
