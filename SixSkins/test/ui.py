import sys,time
from playwright.sync_api import sync_playwright
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--autoplay-policy=no-user-gesture-required'])
    for w,h,n in[(1180,900,'desk'),(390,844,'phone')]:
        pg=b.new_page(viewport={'width':w,'height':h},has_touch=n=='phone')
        pg.on('pageerror',lambda e:print('PAGEERR',e));pg.on('console',lambda m:m.type in('error','warning') and print('CON',m.text[:200]))
        pg.goto('http://127.0.0.1:8123/index.html');pg.wait_for_timeout(700)
        pg.click('#play');pg.wait_for_timeout(1500)
        print(n,pg.evaluate("({kind:SixSkins.web.kind,state:SixSkins.web.ctx.state,cur:document.querySelectorAll('.cur').length,over:document.documentElement.scrollWidth-innerWidth})"))
        pg.screenshot(path=f'/tmp/{n}.png',full_page=True)
    b.close()
