# Clicks through the browser version and measures the sound.  Usage: python3 Tests/web_test.py [picture folder]
import sys, pathlib, asyncio, wave, struct, math
from playwright.async_api import async_playwright
D = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else '/tmp'); URL = pathlib.Path(__file__).resolve().parent.parent.joinpath('Web/index.html').as_uri(); bad = 0
def ok(c, t, v=''):
    global bad; print('ok   ' if c else 'FAIL ', t, v); bad += not c
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--autoplay-policy=no-user-gesture-required', '--no-sandbox']); c = await b.new_context(viewport={'width': 1280, 'height': 900}, accept_downloads=True); g = await c.new_page(); err = []; g.on('pageerror', lambda e: err.append(str(e))); g.on('console', lambda m: m.type == 'error' and err.append(m.text))
        await g.goto(URL); await g.screenshot(path=D / 'start.png'); await g.click('#gob'); await g.wait_for_timeout(500); assert not err, err
        await g.wait_for_selector('#go', state='detached', timeout=30000); await g.wait_for_timeout(600); ok(True, 'starts,', await g.evaluate('kwMode'))
        await g.evaluate('window.an=kwCtx.createAnalyser();an.fftSize=32768;kwNode.connect(an);window.lvl=()=>{const a=new Float32Array(32768);an.getFloatTimeDomainData(a);return Math.sqrt(a.reduce((s,x)=>s+x*x,0)/a.length)}')
        await g.click('#play'); await g.wait_for_timeout(4000); v = await g.evaluate('lvl()'); ok(v > .01, 'plays', v); await g.screenshot(path=D / 'main.png', full_page=True)
        n = await g.inner_text('#pname'); await g.click('#nx'); await g.wait_for_timeout(300); n1 = await g.inner_text('#pname'); await g.click('#pv'); await g.wait_for_timeout(300); ok(n != n1 and await g.inner_text('#pname') == n, 'next / previous preset', f'{n} > {n1}')
        await g.click('#rnd'); await g.wait_for_timeout(300); r = await g.inner_text('#pname'); ok(r.startswith('Random'), 'master random', r); await g.click('#un'); await g.wait_for_timeout(300); ok(await g.inner_text('#pname') == n, 'undo')
        dice = await g.locator('#sec .die, #low .die, #trk .die').count(); ch = 0
        for i in range(dice):
            a = await g.evaluate('JSON.stringify([D.v,D.st])'); await g.locator('#sec .die, #low .die, #trk .die').nth(i).click(); await g.wait_for_timeout(120); ch += a != await g.evaluate('JSON.stringify([D.v,D.st])')
        ok(ch == dice == 14, 'section randoms change something', f'{ch}/{dice}')
        await g.locator('.tr').nth(1).click(); await g.wait_for_timeout(100); k = await g.locator('.k').first.bounding_box(); await g.mouse.move(k['x'] + 20, k['y'] + 20); await g.mouse.down(); await g.mouse.move(k['x'] + 20, k['y'] - 40, steps=6); await g.mouse.up(); u = await g.locator('.k b').first.inner_text(); await g.evaluate("send('d')"); await g.wait_for_timeout(200); ok(u == await g.locator('.k b').first.inner_text(), 'knob value reaches engine', u)
        await g.select_option('#root', '5'); await g.select_option('#scale', '3'); a = await g.evaluate("[D.v[P.root],D.v[P.scale]]"); await g.click('#key'); ok(abs(a[0] - 5 / 11) < .01, 'root and scale', a); await g.click('#key')
        await g.dblclick('#bpm'); await g.keyboard.type('133'); await g.keyboard.press('Enter'); await g.wait_for_timeout(200); ok(abs(await g.evaluate('S.bpm') - 133) < .01, 'BPM typed', await g.evaluate('S.bpm'))
        await g.locator('.s').nth(3).click(); await g.wait_for_timeout(150); await g.screenshot(path=D / 'edit.png', full_page=True)
        await g.click('#pn'); await g.click('#ct button:has-text("Dub Techno")'); await g.wait_for_timeout(200); await g.screenshot(path=D / 'browser.png'); await g.locator('#ls button').nth(9).click(); await g.wait_for_timeout(500); ok(await g.evaluate('D.idx') == 201, 'browser loads', await g.inner_text('#pname')); await g.fill('#qq', 'aurora'); ok(await g.locator('#ls button').count() == 8, 'search'); await g.click('#shut')
        f = D / 'Probe.wav'; w = wave.open(str(f), 'wb'); w.setparams((1, 2, 44100, 0, 'NONE', '')); w.writeframes(b''.join(struct.pack('<h', int(9000 * math.sin(i * .05))) for i in range(88200))); w.close(); await g.set_input_files('#fi', str(f)); await g.wait_for_timeout(700); ok(await g.evaluate("D.user[1]==='Probe'"), 'own sample loads')
        await g.click('#sv'); await g.fill('#nm', 'Test sound'); await g.click('#so'); await g.wait_for_timeout(500); await g.click('#nx'); await g.wait_for_timeout(400); await g.click('#pn'); await g.click('#ct button:has-text("My Sounds")'); await g.click('#ls button:has-text("Test sound")'); await g.wait_for_timeout(700); ok(await g.evaluate("D.name==='Test sound'&&D.user[1]==='Probe'"), 'save and reload with sample')
        await g.locator('.rec').nth(2).click(); await g.click('button:has-text("Record master output")'); await g.wait_for_timeout(1500); await g.locator('.rec').nth(2).click(); await g.wait_for_timeout(500); ok(await g.evaluate("D.user[2].startsWith('Take')"), 'record master into track 3')
        await g.click('#play'); await g.wait_for_timeout(300); ok(not await g.evaluate('S.p'), 'stop'); q = await g.locator('#kb div').nth(12).bounding_box(); await g.mouse.move(q['x'] + 5, q['y'] + 50); await g.mouse.down(); await g.wait_for_timeout(400); vo = await g.evaluate('S.t.map(t=>t[4])'); await g.mouse.up(); ok(sum(vo) >= 1, 'keyboard plays', vo)
        over = await g.evaluate("[...document.querySelectorAll('button,.k span,.k b,select')].filter(e=>e.offsetParent&&e.scrollWidth>e.clientWidth+1).map(e=>(e.textContent||'').slice(0,24))"); ok(not over, 'nothing cut off', over); wd = await g.evaluate("[...document.querySelectorAll('#app *')].filter(e=>e.offsetParent&&e.getBoundingClientRect().right>innerWidth+1).length"); ok(wd == 0, 'nothing past the edge', wd)
        m = await b.new_page(viewport={'width': 390, 'height': 844}); m.on('pageerror', lambda e: err.append(str(e))); await m.goto(URL); await m.click('#gob'); await m.wait_for_selector('#go', state='detached', timeout=60000); await m.wait_for_timeout(1200); sw = await m.evaluate('document.documentElement.scrollWidth'); ok(sw <= 390, 'phone width fits', sw); await m.screenshot(path=D / 'phone.png', full_page=True)
        ok(not err, 'no errors', err[:4]); await b.close()
asyncio.run(main()); sys.exit(bad > 0)
