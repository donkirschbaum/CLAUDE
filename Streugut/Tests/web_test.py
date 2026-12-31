# Klickt die Browser-Version durch und misst den Ton.  Aufruf: python3 Tests/web_test.py [Bildordner]
import sys, pathlib, asyncio, wave, math, struct
from playwright.async_api import async_playwright
D = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else '/tmp'); URL = pathlib.Path(__file__).resolve().parent.parent.joinpath('Web/index.html').as_uri(); bad = 0
def ok(c, t, v=''):
    global bad; print('ok    ' if c else 'FEHLER', t, v); bad += not c
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required']); g = await b.new_page(viewport={'width': 1280, 'height': 800}); err = []
        g.on('pageerror', lambda e: err.append(str(e))); g.on('console', lambda m: m.type == 'error' and err.append(m.text))
        await g.goto(URL); await g.wait_for_function('window.ready&&window.audioNode', timeout=20000); ev = g.evaluate; wait = g.wait_for_timeout; ok(True, 'Startet als', await ev('audioMode'))
        await ev('window.an=audioCtx.createAnalyser();an.fftSize=32768;audioNode.connect(an);window.lvl=()=>{const a=new Float32Array(32768);an.getFloatTimeDomainData(a);return Math.sqrt(a.reduce((s,x)=>s+x*x,0)/a.length)}')
        for k in 'adg': await g.keyboard.down(k)
        await wait(2500); ok(await ev('lvl()') > .01, 'Akkord klingt', await ev('lvl()')); ok(await ev('view[2]') == 3, 'Drei Stimmen')
        n0 = await ev('S.name'); await g.click('#next'); n1 = await ev('S.name'); await g.click('#prev'); ok(n0 != n1 and await ev('S.name') == n0, 'Vor und zurueck', f'{n0} / {n1}')
        await g.click('#random'); await wait(900); ok('Random' in await ev('S.cat') and await ev('lvl()') > .001, 'Master Random', await ev('S.name+" "+lvl()'))
        await g.click('#undo'); ok(await ev('S.name') == n0, 'Undo'); await g.click('#redo'); ok(await ev('S.name') != n0, 'Redo'); await g.click('#undo')
        secs = await ev("[...document.querySelectorAll('section')].map(s=>s.dataset.g)"); fail = []
        for s in secs:
            await ev('window.b4=S.v.slice()'); await g.click(f'section[data-g="{s}"] .die'); r = await ev('S.v.map((x,i)=>Math.abs(x-b4[i])>1e-6?PAR[i].g:0).filter(Boolean)')
            if not r or set(r) != {s}: fail.append((s, r))
        ok(len(secs) == 14 and not fail, 'Jede der 14 Sektionen hat eigenes Random, das nur sie aendert', fail)
        k = await g.locator('section[data-g="filter"] .k').nth(1).bounding_box(); v0 = await ev('S.v[ID.cutoff]'); await g.mouse.move(k['x'] + 20, k['y'] + 20); await g.mouse.down(); await g.mouse.move(k['x'] + 20, k['y'] + (90 if v0 > .5 else -50), steps=5); await g.mouse.up(); ok(abs(await ev('S.v[ID.cutoff]') - v0) > .1, 'Regler drehen')
        r = await g.locator('#wave').bounding_box(); await g.mouse.click(r['x'] + r['width'] * .75, r['y'] + 120); ok(abs(await ev('S.v[0]') - .75) < .01, 'Position im Bild')
        for kk in 'adg': await g.keyboard.up(kk)
        await ev('loadFactory(0)'); await g.click('#panic'); await g.click('#scaleon'); await g.select_option('#root', '2'); await g.select_option('#scale', '0'); await wait(200); await g.keyboard.down('a'); await wait(200); s = await ev('[...Array(128).keys()].filter(k=>view[6+(k>>4)]>>(k&15)&1)'); ok(s == [59], 'Scale D Major: C4 wird B3', s); await g.keyboard.up('a'); await g.screenshot(path=D / 'scale.png'); ok(await ev('SC.length') == 20 and await ev("SC.every((m,i)=>m&1)"), 'Leitern der Tasten')
        await g.click('#name'); await g.fill('#q', 'bells'); ok(await g.locator('.pr').count() >= 4, 'Suche', await g.locator('.pr').count()); await g.locator('.pr button').nth(2).click(); await wait(150); ok(await ev('S.cat') == 'Bells', 'Preset aus der Liste'); await g.locator('.star').first.click(); await g.fill('#q', ''); await g.click('#cats button:has-text("Favorites")'); ok(await g.locator('.pr').count() == 1, 'Favorit'); await g.click('#bclose')
        f = D / 'Probe.wav'; w = wave.open(str(f), 'wb'); w.setparams((1, 2, 44100, 0, 'NONE', '')); w.writeframes(b''.join(struct.pack('<h', int(9000 * math.sin(i * .037))) for i in range(88200))); w.close()
        await g.set_input_files('#file', str(f)); await wait(600); ok(await ev('S.smp') == 72 and await ev("$('src').selectedOptions[0].textContent") == 'Probe', 'Eigenes Sample'); await g.click('#save'); await g.fill('#sname', 'My Test'); await g.click('#sok'); await wait(300)
        await g.reload(); await g.wait_for_function('window.ready&&window.audioNode'); await wait(300); await g.click('#name'); await g.click('#cats button:has-text("User")'); await g.click('.pr button:has-text("My Test")'); await wait(400); ok(await ev('S.smp') == 72 and await ev('S.user.data.length') == 88200, 'Eigenes Preset samt Sample ueberlebt Neuladen'); await g.click('#bclose')
        # MIDI-Clock: 24 Schlaege je Viertel
        await g.click('#hold'); await g.click('#host'); ok(await ev('S.host') and not await ev('synced()'), 'Host-Taste ohne Clock faellt auf eigenes Tempo zurueck')
        over = await ev("[...document.querySelectorAll('button,.k span,.k em,h2')].filter(e=>e.offsetParent&&e.scrollWidth>e.clientWidth+2).map(e=>e.textContent.slice(0,30))"); ok(not over, 'Nichts abgeschnitten', over); low = await ev("[...document.querySelectorAll('#app *')].filter(e=>e.offsetParent&&(e.getBoundingClientRect().right>1281||e.getBoundingClientRect().bottom>801)).map(e=>e.id||e.className||e.tagName)"); ok(not low, 'Nichts ragt hinaus', low[:5])
        # alle Presets laden, keins darf Fehler werfen
        ok(await ev('(()=>{for(let i=0;i<BANK.presets.length;i++){const v=unpack(BANK.presets[i][2]);if(v.length!==nGlobal||v.some(x=>!(x>=0&&x<=1)))return i}return -1})()') == -1, 'Alle Presets lesbar', await ev('BANK.presets.length'))
        await ev("$('hint').hidden=true"); await g.click('#hold') ; m = await b.new_page(viewport={'width': 390, 'height': 844}); m.on('pageerror', lambda e: err.append(str(e))); await m.goto(URL); await m.wait_for_timeout(1200); ok(await m.evaluate('document.documentElement.scrollWidth') <= 390, 'Handybreite passt'); await m.screenshot(path=D / 'phone.png')
        ok(not err, 'Keine Fehlermeldungen', err[:4]); await b.close()
asyncio.run(main()); sys.exit(bad > 0)
