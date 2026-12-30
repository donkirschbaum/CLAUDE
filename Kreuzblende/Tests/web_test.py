# Klickt die Browser-Version durch und misst den Ton.  Aufruf: python3 Tests/web_test.py [Bildordner]
import sys, pathlib, asyncio
from playwright.async_api import async_playwright
D = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else '/tmp'); URL = pathlib.Path(__file__).resolve().parent.parent.joinpath('Web/index.html').as_uri(); bad = 0
def ok(c, t, v=''):
    global bad; print('ok    ' if c else 'FEHLER', t, v); bad += not c
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required']); c = await b.new_context(viewport={'width': 1280, 'height': 820}, accept_downloads=True); g = await c.new_page(); err = []; g.on('pageerror', lambda e: err.append(str(e))); g.on('console', lambda m: m.type == 'error' and err.append(m.text))
        await g.goto(URL); await g.screenshot(path=D / 'start.png'); await g.click('#gob'); await g.wait_for_selector('#go', state='detached', timeout=30000); await g.wait_for_function('D&&L&&S&&W', timeout=20000); ok(True, 'Startet,', await g.evaluate('kbMode'))
        await g.evaluate('window.an=kbCtx.createAnalyser();an.fftSize=32768;kbNode.connect(an);window.lvl=()=>{const a=new Float32Array(32768);an.getFloatTimeDomainData(a);return Math.sqrt(a.reduce((s,x)=>s+x*x,0)/a.length)}')
        await g.click('#play'); await g.wait_for_timeout(2500); v = await g.evaluate('lvl()'); ok(v > .02, 'Klang läuft', v)
        await g.screenshot(path=D / 'haupt.png')
        r = await g.locator('#fx').bounding_box(); await g.mouse.move(r['x'] + 30, r['y'] + 30); await g.mouse.down(); await g.mouse.move(r['x'] + r['width'] * .7, r['y'] + 30, steps=8); await g.mouse.up(); await g.wait_for_timeout(300); h = await g.evaluate('S.h[0]'); ok(.6 < h < .8, 'Crossfader', h)
        st = g.locator('.t').nth(3).locator('.st div'); n0 = await g.evaluate('D.st[3].filter(Boolean).length'); await st.nth(1).click(); n1 = await g.evaluate('D.st[3].filter(Boolean).length'); ok(n0 != n1, 'Step setzen', f'{n0} -> {n1}')
        await st.nth(1).click(button='right'); await g.click('.tab:nth-child(3)'); k = await g.locator('.k').nth(1).bounding_box(); await g.mouse.move(k['x'] + k['width'] / 2, k['y'] + k['height'] / 2); await g.mouse.down(); await g.mouse.move(k['x'] + k['width'] / 2, k['y'] - 60, steps=6); await g.mouse.up(); await g.wait_for_timeout(100)
        lk = await g.evaluate('D.st[3][1]&&D.st[3][1].lk[17]'); await g.evaluate("send('d')"); await g.wait_for_timeout(200); l2 = await g.evaluate('D.st[3][1]&&D.st[3][1].lk[17]'); ok(lk is not None and abs(lk - (l2 or 0)) < 1e-3, 'Parameter-Lock kommt im Kern an', l2); await g.screenshot(path=D / 'lock.png'); await g.click('#stx')
        await g.click('[data-g="3"]'); await g.click('.tab:nth-child(5)'); await g.wait_for_timeout(200); await g.screenshot(path=D / 'szene.png'); await g.click('[data-g="0"]')
        await g.click('#pre'); await g.click('.ct button:has-text("Acid")'); await g.wait_for_timeout(200); await g.screenshot(path=D / 'sets.png'); await g.locator('#br .ls button').nth(4).click(); await g.wait_for_timeout(900); nm = await g.evaluate('D.set'); ok(nm == 164, 'Set laden', nm); ok(await g.evaluate('lvl()') > .02, 'Spielt nach dem Wechsel weiter'); await g.click('#br .cl')
        await g.click('#snd'); await g.locator('#br .ls button').nth(3).click(); await g.wait_for_timeout(300); await g.click('#br .cl'); await g.click('#smp'); await g.fill('#q', 'glocke'); ok(await g.locator('#br .ls button').count() >= 3, 'Suche'); await g.click('#br .cl')
        await g.click('#und'); await g.wait_for_timeout(200)
        import wave, math, struct; f = D / 'Probe.wav'; w = wave.open(str(f), 'wb'); w.setparams((1, 2, 44100, 0, 'NONE', '')); w.writeframes(b''.join(struct.pack('<h', int(9000 * math.sin(i * .05))) for i in range(88200))); w.close()
        await g.set_input_files('#fi', str(f)); await g.wait_for_timeout(900); ok(await g.evaluate("D.slots.some(s=>s[1]==='Probe'&&s[4]<0)"), 'Eigenes Sample laden')
        await g.click('#sav'); await g.fill('#nm', 'Testprojekt'); await g.click('#so'); await g.wait_for_timeout(600); await g.evaluate("send('Y 0')"); await g.wait_for_timeout(400); await g.click('#pre'); await g.click('.ct button:has-text("Eigene")'); await g.click('.ls button:has-text("Testprojekt")'); await g.wait_for_timeout(700); ok(await g.evaluate("D.name==='Testprojekt'&&D.slots.some(s=>s[1]==='Probe')"), 'Projekt sichern und wieder laden, samt Sample'); await g.click('#br .cl')
        await g.click('#exp'); await g.select_option('#xb', '1')
        async with g.expect_download(timeout=60000) as d: await g.click('#xm')
        q = D / 'export.wav'; await (await d.value).save_as(q); data = q.read_bytes(); bpm = await g.evaluate('D.bpm'); ok(abs((len(data) - 44) / 6 - 44100 * 240 / bpm) < 1 and max(data[2000:9000]) > 10, 'WAV-Export, exakte Länge', (len(data) - 44) // 6); await g.click('#ex .cl')
        await g.click('#songb'); await g.wait_for_timeout(200); await g.screenshot(path=D / 'song.png'); await g.click('#song .cl')
        await g.click('#play'); await g.wait_for_timeout(300); ok(not await g.evaluate('S.s[0]'), 'Stop'); over = await g.evaluate("[...document.querySelectorAll('button,.k,.nb')].filter(e=>e.offsetParent&&e.scrollWidth>e.clientWidth+2&&!['pre'].includes(e.id)&&!e.classList.contains('sn')).map(e=>e.textContent.slice(0,30))"); ok(not over, 'Nichts abgeschnitten', over); w = await g.evaluate("[...document.querySelectorAll('#app *')].filter(e=>e.offsetParent&&e.getBoundingClientRect().right>innerWidth+1).length"); ok(w == 0, 'Nichts ragt über den Rand', w); vis = await g.evaluate("[...document.querySelectorAll('.st div')].filter(e=>!e.offsetWidth).length"); ok(vis == 0, 'Alle 128 Steps sichtbar', vis)
        m = await b.new_page(viewport={'width': 390, 'height': 844}); m.on('pageerror', lambda e: err.append(str(e))); await m.goto(URL); await m.click('#gob'); await m.wait_for_selector('#go', state='detached', timeout=30000); await m.wait_for_timeout(1500); ok(await m.evaluate('document.documentElement.scrollWidth') <= 390, 'Handybreite passt', await m.evaluate('document.documentElement.scrollWidth')); await m.screenshot(path=D / 'handy.png')
        ok(not err, 'Keine Fehlermeldungen', err[:4]); await b.close()
asyncio.run(main()); sys.exit(bad > 0)
