# Test der Browser-Version: Ton, Presets, Regler, Kabel ziehen und tippen, Aufnahme, Handyformat
import asyncio, sys, os
from playwright.async_api import async_playwright
U = 'file://' + os.path.abspath(os.path.join(os.path.dirname(__file__), '../Web/index.html')); OUT = sys.argv[1] if len(sys.argv) > 1 else '/tmp'; bad = 0
def ok(c, t, v=''):
    global bad; print('ok    ' if c else 'FEHLER', t, v); bad += not c
async def mid(g, q):
    l = g.locator(q); await l.scroll_into_view_if_needed(); b = await l.bounding_box(); return b['x'] + b['width'] / 2, b['y'] + b['height'] / 2
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required'])
        for nm, w, h, touch in (('desktop', 1360, 820, False), ('phone', 390, 844, True), ('tablet', 820, 1100, True), ('quer', 844, 390, True)):
            c = await b.new_context(viewport={'width': w, 'height': h}, has_touch=touch, device_scale_factor=1.5); g = await c.new_page(); er = []; g.on('pageerror', lambda e: er.append(str(e))); g.on('console', lambda m: er.append(m.text) if m.type == 'error' else None)
            await g.goto(U); await g.wait_for_timeout(300); ok(await g.evaluate('document.documentElement.scrollWidth<=innerWidth'), nm + ': passt in die Breite')
            await g.click('#power'); pk = 0
            for _ in range(20): await g.wait_for_timeout(100); pk = max(pk, await g.evaluate('drTest.peak'))
            ok(pk > .05, nm + ': Ton', round(pk, 3)); await g.screenshot(path=f'{OUT}/{nm}.png', full_page=True)
            await g.click('#unplug'); ok(not any(await g.evaluate('drTest.C')), nm + ': alle Kabel raus')
            o, i = '[data-jack="o:A.XOR"]', '[data-jack="i:A.CVF"]'; mask = lambda: g.evaluate("drTest.C[drTest.INS.indexOf('A.CVF')]")
            await g.locator(o).scroll_into_view_if_needed(); a = await mid(g, o); z = await mid(g, i); a = await mid(g, o)
            if touch: await g.touchscreen.tap(*a); await g.touchscreen.tap(*z)
            else: await g.mouse.move(*a); await g.mouse.down(); await g.mouse.move(a[0] + 20, a[1] + 40, steps=4); await g.mouse.move(*z, steps=6); await g.mouse.up()
            ok(await mask() == 1 << 4, nm + ': Kabel gesteckt', await mask())
            if nm == 'desktop':
                await g.screenshot(path=f'{OUT}/cable.png'); await g.mouse.move(*z); await g.mouse.down(); await g.mouse.move(z[0] + 30, z[1] - 90, steps=6); await g.mouse.up(); ok(await mask() == 0, 'Kabel herausgezogen')
                await g.click('#undo'); ok(await mask() == 16, 'Undo bringt es zurueck'); k = await mid(g, '[data-id=A_cut]'); v = await g.evaluate('drTest.V[drTest.ix.A_cut]'); await g.mouse.move(*k); await g.mouse.down(); await g.mouse.move(k[0], k[1] - 50, steps=5); await g.screenshot(path=f'{OUT}/tip.png'); await g.mouse.up(); ok(await g.evaluate('drTest.V[drTest.ix.A_cut]') > v + .2, 'Regler ziehen')
                await g.click('[data-id=B_mode]'); ok(await g.evaluate('drTest.V[drTest.ix.B_mode]') == 1, 'Schalter')
                n = await g.evaluate('drTest.name'); await g.click('#next'); m = await g.evaluate('drTest.name'); ok(m != n, 'Naechstes Preset', m); await g.click('#random'); ok((await g.evaluate('drTest.name')).startswith('Random'), 'Random')
                await g.click('#rec'); await g.wait_for_timeout(1500)
                async with g.expect_download() as d: await g.click('#rec')
                f = await (await d.value).path(); s = os.path.getsize(f); ok(s > 200000 and open(f, 'rb').read(4) == b'RIFF', 'Aufnahme als WAV', s)
                await g.click('#save'); await g.fill('#newname', 'Mein Patch'); await g.click('#dosave'); await g.wait_for_timeout(500); v = await g.evaluate('[drTest.V,drTest.C]'); await g.reload(); await g.wait_for_timeout(300); ok(await g.evaluate('drTest.name') == 'Mein Patch' and await g.evaluate('[drTest.V,drTest.C]') == v, 'Speichern uebersteht Neuladen'); await g.click('#help'); await g.wait_for_timeout(200); await g.screenshot(path=f'{OUT}/help.png')
            ok(not er, nm + ': keine Fehler', er[:3]); await c.close()
        await b.close()
    print(f'{bad} Fehler' if bad else 'Alles in Ordnung'); sys.exit(bad > 0)
asyncio.run(main())
