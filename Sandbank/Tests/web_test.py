# Test der Browser-Version: Ton, Presets, Schritte, Bedienung, Handyformat
import asyncio, sys, os
from playwright.async_api import async_playwright
U = 'file://' + os.path.abspath(os.path.join(os.path.dirname(__file__), '../Web/index.html')); OUT = sys.argv[1] if len(sys.argv) > 1 else '/tmp'; bad = 0
def ok(c, t, v=''):
    global bad; print('ok    ' if c else 'FEHLER', t, v); bad += not c
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required'])
        for nm, w, h, touch in (('desktop', 1360, 900, False), ('phone', 390, 844, True), ('small', 340, 700, True), ('tablet', 820, 1100, True)):
            c = await b.new_context(viewport={'width': w, 'height': h}, has_touch=touch, device_scale_factor=1.5); g = await c.new_page(); er = []; g.on('pageerror', lambda e: er.append(str(e))); g.on('console', lambda m: er.append(m.text) if m.type == 'error' else None); E = g.evaluate
            await g.goto(U); await g.wait_for_function('window.sbTest', timeout=20000); n0 = await E('sbTest.name'); ok(await E('document.documentElement.scrollWidth<=innerWidth'), nm + ': passt in die Breite', await E('document.documentElement.scrollWidth'))
            await g.click('#play'); await g.wait_for_timeout(1800); pk = 0
            for _ in range(10): pk = max(pk, await E('sbTest.M[0]')); await g.wait_for_timeout(100)
            ok(pk > .05, nm + ': Ton', round(pk, 3)); await g.screenshot(path=f'{OUT}/{nm}.png', full_page=True); ok(await E("sbTest.node.constructor.name") == 'AudioWorkletNode', nm + ': AudioWorklet')
            await g.click('#next'); n1 = await E('sbTest.name'); await g.click('#prev'); ok(n1 != n0 and await E('sbTest.name') == n0, nm + ': vor und zurueck', n1)
            await g.click('#rand'); await g.wait_for_timeout(500); ok(await E('sbTest.name') not in (n0, n1), nm + ': Random', await E('sbTest.name'))
            async def dragk(i, dy):
                k = g.locator(f'[data-id={i}]'); await k.scroll_into_view_if_needed(); q = await k.bounding_box(); await g.mouse.move(q['x'] + 25, q['y'] + 25); await g.mouse.down(); await g.mouse.move(q['x'] + 25, q['y'] + 25 + dy, steps=6); await g.mouse.up()
            if nm == 'desktop':
                a = await E('sbTest.V[sbTest.ix.bpm]'); await dragk('bpm', -50); z = await E('sbTest.V[sbTest.ix.bpm]'); ok(z != a, 'BPM ziehen', f'{a:.0f} -> {z:.0f}'); await g.click('#next'); ok(await E('sbTest.V[sbTest.ix.bpm]') == z, 'BPM bleibt beim Presetwechsel')
                q = await g.locator('#bc').bounding_box(); a = await E('Array.from(sbTest.V)'); await g.mouse.move(q['x'] + q['width'] * .29, q['y'] + 100); await g.mouse.down(); await g.mouse.move(q['x'] + q['width'] * .29, q['y'] + 250, steps=4); await g.mouse.up(); ok(await E('sbTest.V[sbTest.ix.b1+3]') < .35, 'Band ziehen')
                await g.mouse.move(q['x'] + 200, q['y'] + 15); await g.mouse.down(); await g.mouse.move(q['x'] + q['width'] * .5, q['y'] + 15, steps=4); await g.mouse.up(); ok(abs(await E('sbTest.V[sbTest.ix.cut]') - .5) < .02, 'Cutoff-Marke ziehen')
                for s in ('bank', 'osc', 'env', 'lfo1', 'lfo2', 'seq', 'arp', 'fx'):
                    a = await E('[...sbTest.V,...sbTest.PT]'); await g.click(f'[data-dice={s}]'); await g.wait_for_timeout(250); z = await E('[...sbTest.V,...sbTest.PT]'); d = sum(x != y for x, y in zip(a, z)); ok(d, 'Wuerfel ' + s, d)
                await g.click('#undo'); ok(await E('[...sbTest.V,...sbTest.PT].every((x,i)=>x===' + str(a).replace('True','1') + '[i])'), 'Undo')
                gc = g.locator('#gc'); await gc.scroll_into_view_if_needed(); await g.click('#rows button >> nth=5'); await g.click('#tc'); q = await gc.bounding_box(); y = q['y'] + q['height'] / 15 * 5.5; await g.mouse.move(q['x'] + 10, y); await g.mouse.down(); await g.mouse.move(q['x'] + q['width'] / 16 * 3.5, y, steps=6); await g.mouse.up(); ok(await E('[...sbTest.PT.slice(12*67+3,12*67+9)].join()') == '127,127,127,127,0,0', 'Schritte malen', await E('[...sbTest.PT.slice(12*67+3,12*67+9)].join()'))
                await g.mouse.click(q['x'] + 10, q['y'] + 10); ok(await g.is_visible('#note'), 'Noten-Leiste'); await g.click('#note >> text=Rest >> nth=-1'); await g.keyboard.press('a'); await g.keyboard.press('d'); await g.wait_for_timeout(100); ok(await E('sbTest.PT[3]>0&&[...sbTest.PT.slice(1005,1009)].join()') == '64,68,0,0', 'Akkord in Schritt schreiben', await E('[...sbTest.PT.slice(1005,1009)].join()')); await g.screenshot(path=f'{OUT}/note.png'); await g.click('#note >> text=Done')
                await g.wait_for_timeout(300)
                async with g.expect_download() as dd: await g.click('#audio')
                f = await dd.value; ok(f.suggested_filename.endswith('.wav') and os.path.getsize(await f.path()) > 500000, 'WAV speichern', f.suggested_filename)
                await g.click('#save'); await g.fill('#sn', 'My Sound'); await g.keyboard.press('Enter'); await g.wait_for_timeout(200); v = await E('[...sbTest.PT].join()'); await g.reload(); await g.wait_for_function('window.sbTest'); await E("sbTest.load('User',0)"); ok(await E('sbTest.name') == 'My Sound' and await E('[...sbTest.PT].join()') == v, 'Eigenes Preset uebersteht Neuladen'); ok(await E('sbTest.flat().length') == 2049, 'Alle Presets in der Liste')
                import wave, struct, math; pth = '/tmp/in.wav'; W = wave.open(pth, 'wb'); W.setnchannels(1); W.setsampwidth(2); W.setframerate(44100); W.writeframes(b''.join(struct.pack('<h', int(12000 * math.sin(i * .15))) for i in range(44100))); W.close()
                await E("sbTest.load('Leads',0)"); await g.set_input_files('#infile', pth); await g.wait_for_timeout(1200); pk = 0
                for _ in range(5): pk = max(pk, await E('sbTest.M[0]')); await g.wait_for_timeout(60)
                ok(pk > .01, 'Audio-Datei klingt durch die Filterbank', round(pk, 3)); await g.reload(); await g.wait_for_function('window.sbTest')
            await g.evaluate('scrollTo(0,0)'); await g.click('#pn'); await g.fill('#q', 'lantern'); await g.wait_for_timeout(200); k = await g.locator('#list button').count(); ok(k > 3, nm + ': Suche', k); await g.fill('#q', ''); await g.click('#cats >> text="Pads"'); await g.wait_for_timeout(200); await g.screenshot(path=f'{OUT}/{nm}-lib.png'); await g.locator('#list button').nth(30).click(); await g.click('#close')
            if await E('sbTest.playing'): await g.click('#play')
            await E("sbTest.load('Keys',0)"); k = g.locator('#keys .w').nth(3); await k.scroll_into_view_if_needed(); q = await k.bounding_box(); await g.wait_for_timeout(2500); await g.mouse.move(q['x'] + 8, q['y'] + q['height'] - 10); await g.mouse.down(); pk = 0
            for _ in range(12): pk = max(pk, await E('sbTest.M[0]')); await g.wait_for_timeout(60)
            await g.mouse.up(); ok(pk > .03, nm + ': Taste klingt', round(pk, 3)); ok(not er, nm + ': keine Fehler', er[:3]); await c.close()
        await b.close()
    print(f'{bad} Fehler' if bad else 'Alles in Ordnung'); sys.exit(bad > 0)
asyncio.run(main())
