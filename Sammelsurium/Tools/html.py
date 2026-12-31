#!/usr/bin/env python3
"""index.html (browser, everything inside) and plugin.html (user interface only). usage: html.py <wasm build dir>"""
import sys,os,gzip,base64,json,re
H=os.path.dirname(os.path.dirname(os.path.abspath(__file__)));W=H+'/Web/';B=sys.argv[1] if len(sys.argv)>1 else ''
r=lambda f,m='r':open(f,m).read(); b=lambda x:base64.b64encode(x).decode()
fonts=''.join("@font-face{font-family:'%s';font-weight:%s;src:url(data:font/woff2;base64,%s)}"%(n,w,b(r(W+'fonts/'+f,'rb'))) for n,w,f in [('Archivo Narrow',500,'archivo-narrow-latin-500-normal.woff2'),('Archivo Narrow',700,'archivo-narrow-latin-700-normal.woff2'),('Rubik Mono One',400,'rubik-mono-one-latin-400-normal.woff2')])
esc=lambda s:s.replace('</','<\\/')
page=r(W+'page.html').replace('/*FONTS*/',fonts)
def make(out,data):
    p=page
    for k,v in (('<!--DATA-->',data),('/*GEN*/',esc(r(W+'gen.js'))),('/*APP*/',esc(r(W+'app.js')))): i=p.index(k); p=p[:i]+v+p[i+len(k):]
    open(out,'w',encoding='utf-8').write(p); print(out,len(p)//1024,'KB')
T=lambda i,t,x:f'<script type="{t}" id="{i}">{x}</script>\n'
base=T('cat','application/json',esc(r(W+'catalogue.json')))+T('bank','application/json',r(W+'presets.json'))
make(W+'plugin.html',base)
if B:
    g=r(B+'/engine.js'); poly="var self=globalThis;if(!globalThis.performance)globalThis.performance={now:()=>Date.now()};if(!globalThis.crypto)globalThis.crypto={getRandomValues:a=>{for(let i=0;i<a.length;i++)a[i]=Math.random()*256;return a}};if(typeof importScripts==='undefined'&&typeof window==='undefined')globalThis.importScripts=()=>{};if(!globalThis.location)globalThis.location={href:''};\n"
    eng=T('eng','text/plain',esc(poly+g+'\n'+r(W+'engine.js')))
    if len(sys.argv)>2: make(sys.argv[2],base+eng) # Seite mit engine.wasm und samples.pack daneben
    make(W+'index.html',base+eng+T('pack','text/plain',b(gzip.compress(r(W+'samples.pack','rb'),9)))+T('wasm','text/plain',b(gzip.compress(r(B+'/engine.wasm','rb'),9))))
