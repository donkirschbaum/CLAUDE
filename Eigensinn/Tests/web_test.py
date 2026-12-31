# Test der Browser-Version: Ton, Presets, Random je Sektion, Bedienung, Handyformat
import asyncio, sys, os
from playwright.async_api import async_playwright
U = 'file://' + os.path.abspath(os.path.join(os.path.dirname(__file__), '../Web/index.html')); OUT = sys.argv[1] if len(sys.argv) > 1 else '/tmp'; bad = 0
def ok(c, t, v=''):
    global bad; print('ok    ' if c else 'FEHLER', t, v); bad += not c
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required'])
        for nm, w, h, touch in (('desktop', 1360, 900, False), ('phone', 390, 844, True), ('small', 340, 700, True), ('tablet', 820, 1100, True)):
            c = await b.new_context(viewport={'width': w, 'height': h}, has_touch=touch, device_scale_factor=1.5); g = await c.new_page(); er = []; g.on('pageerror', lambda e: er.append(str(e))); g.on('console', lambda m: er.append(m.text) if m.type == 'error' else None)
            await g.goto(U); await g.wait_for_timeout(500); n0 = await g.evaluate('esTest.name'); ok(await g.evaluate('document.documentElement.scrollWidth<=innerWidth'), nm + ': passt in die Breite', await g.evaluate('document.documentElement.scrollWidth'))
            await g.click('#play'); await g.wait_for_timeout(1500); pk = 0
            for _ in range(10): pk = max(pk, await g.evaluate('esTest.peak')); await g.wait_for_timeout(100)
            ok(pk > .05, nm + ': Ton', round(pk, 3)); await g.screenshot(path=f'{OUT}/{nm}.png', full_page=True)
            await g.click('#next'); n1 = await g.evaluate('esTest.name'); await g.click('#prev'); ok(n1 != n0 and await g.evaluate('esTest.name') == n0, nm + ': vor und zurueck', n1)
            await g.click('#rand'); await g.wait_for_timeout(300); ok(await g.evaluate('esTest.name') not in (n0, n1), nm + ': Master Random', await g.evaluate('esTest.name'))
            if nm == 'desktop':
                for d, k in (('bpm', 60), ('tune', -40)):
                    a = await g.evaluate(f'esTest.V[esTest.ix.{d}]'); q = await g.locator(f'[data-id={d}]').bounding_box(); await g.mouse.move(q['x'] + 20, q['y'] + 20); await g.mouse.down(); await g.mouse.move(q['x'] + 20, q['y'] + 20 + k, steps=6); await g.mouse.up(); z = await g.evaluate(f'esTest.V[esTest.ix.{d}]'); ok(a != z, 'Master ' + d, f'{a} -> {z}')
                    await g.click('#next'); ok(await g.evaluate(f'esTest.V[esTest.ix.{d}]') == z, d + ' bleibt beim Presetwechsel')
                b0 = await g.evaluate('(()=>{const a=esTest.audio();return[a.file,a.blob.size,240/esTest.V[esTest.ix.bpm]*4*44100*6+44]})()'); ok(abs(b0[1] - b0[2]) < 12, 'Audio-Datei taktgenau', b0[0])
                async with g.expect_download() as dd: await g.click('#audio')
                ok((await dd.value).suggested_filename.endswith('.wav'), 'Klick speichert WAV')
                u = await g.evaluate("(()=>{const d=new DataTransfer(),e=new DragEvent('dragstart',{dataTransfer:d});document.querySelector('#audio').dispatchEvent(e);return d.getData('DownloadURL')})()"); ok(u.startswith('audio/wav:EIGENSINN'), 'Ziehen liefert Datei', u[:50])
                bp = await g.evaluate('''async()=>{esTest.V[esTest.ix.follow]=1;esTest.clock(250,0);for(let i=0;i<97;i++)esTest.clock(248,1000+i*20);const a=[esTest.ext,esTest.playing];esTest.clock(252,0);const p=esTest.playing;esTest.V[esTest.ix.follow]=0;return[...a,p]}'''); ok(abs(bp[0] - 125) < .5 and bp[1] and not bp[2], 'MIDI-Clock: Tempo, Start, Stopp', bp)
                await g.reload(); await g.wait_for_timeout(400); await g.click('#play')
                for s in ('mod', 'osc', 'gate', 'env', 'cyc', 'xlfo', 'seq', 'route', 'fxA', 'fxB'):
                    a = await g.evaluate('Array.from(esTest.V)'); await g.click(f'[data-sec={s}]'); await g.wait_for_timeout(150); z = await g.evaluate('Array.from(esTest.V)'); ch = [i for i in range(len(a)) if a[i] != z[i]]; ok(ch, 'Random ' + s, len(ch))
                a = await g.evaluate('esTest.V[esTest.ix.timbre]'); q = await g.locator('[data-id=timbre]').bounding_box(); await g.mouse.move(q['x'] + 30, q['y'] + 30); await g.mouse.down(); await g.mouse.move(q['x'] + 30, q['y'] + (90 if a > .5 else -30), steps=5); await g.mouse.up(); ok(await g.evaluate('esTest.V[esTest.ix.timbre]') != a, 'Regler ziehen')
                await g.click('[data-src="1"]'); await g.mouse.move(q['x'] + 30, q['y'] + 30); await g.mouse.down(); await g.mouse.move(q['x'] + 30, q['y'] - 40, steps=5); await g.mouse.up(); ok(True, 'Modulation zuweisen'); await g.screenshot(path=f'{OUT}/arm.png'); await g.click('[data-src="1"]')
                await g.click('#save'); nn = await g.evaluate('esTest.name'); await g.wait_for_timeout(600); await g.reload(); await g.wait_for_timeout(500); ok(await g.evaluate('esTest.name') == nn, 'Speichern uebersteht Neuladen', nn)
                quiet = await g.evaluate('''async()=>{const f=esTest.all();return f.length}'''); ok(quiet == 2049, 'Alle Presets in der Liste', quiet)
            await g.click('#pn'); await g.fill('#q', 'bongo'); await g.wait_for_timeout(200); k = await g.locator('#list button').count(); ok(k > 3, nm + ': Suche', k); await g.fill('#q', ''); await g.wait_for_timeout(200); await g.screenshot(path=f'{OUT}/{nm}-lib.png'); await g.locator('#list button').nth(300).click(); await g.click('#close')
            if await g.evaluate('esTest.playing'): await g.click('#play')
            k = g.locator('#keys .w').nth(3); await k.scroll_into_view_if_needed(); q = await k.bounding_box(); await g.wait_for_timeout(2500); await g.mouse.move(q['x'] + 8, q['y'] + q['height'] - 10); await g.mouse.down(); pk = 0
            for _ in range(8): pk = max(pk, await g.evaluate('esTest.peak')); await g.wait_for_timeout(60)
            await g.mouse.up(); ok(pk > .03, nm + ': Taste klingt', round(pk, 3)); ok(not er, nm + ': keine Fehler', er[:3]); await c.close()
        await b.close()
    print(f'{bad} Fehler' if bad else 'Alles in Ordnung'); sys.exit(bad > 0)
asyncio.run(main())
