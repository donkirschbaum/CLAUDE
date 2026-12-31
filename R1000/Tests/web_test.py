# Browser version: sound, presets, random, sample library, export, phone layout
import asyncio, sys, os, zipfile, wave, struct, math
from playwright.async_api import async_playwright
U = 'file://' + os.path.abspath(os.path.join(os.path.dirname(__file__), '../Web/index.html')); OUT = sys.argv[1] if len(sys.argv) > 1 else '/tmp'; bad = 0
def ok(c, t, v=''):
    global bad; print('ok    ' if c else 'FAIL  ', t, v); bad += not c
def tone(p, f=440):
    w = wave.open(p, 'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(44100); w.writeframes(b''.join(struct.pack('<hh', int(20000 * math.sin(i * f / 7018.7) * math.exp(-i / 6000)), int(9000 * math.sin(i * f / 7018.7) * math.exp(-i / 6000))) for i in range(22050))); w.close()
async def main():
    tone('/tmp/My Tone.wav')
    async with async_playwright() as p:
        b = await p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required'])
        for nm, w, h, touch in (('desktop', 1400, 960, False), ('tablet', 900, 1100, True), ('phone', 390, 844, True), ('small', 340, 700, True)):
            c = await b.new_context(viewport={'width': w, 'height': h}, has_touch=touch, accept_downloads=True); g = await c.new_page(); er = []; g.on('pageerror', lambda e: er.append(str(e))); g.on('console', lambda m: er.append(m.text) if m.type == 'error' else None)
            async def peak(n=12):
                k = 0
                for _ in range(n): k = max(k, await g.evaluate('r1.m?r1.m[0]:0')); await g.wait_for_timeout(80)
                return k
            await g.goto(U); await g.wait_for_function('window.r1ready'); n0 = await g.evaluate('r1.name'); sw = await g.evaluate('document.documentElement.scrollWidth'); ok(sw <= w, nm + ': fits', sw)
            await g.click('#play'); await g.wait_for_timeout(900); ok(await peak() > .05, nm + ': plays'); await g.screenshot(path=f'{OUT}/{nm}.png', full_page=True)
            await g.click('#next'); n1 = await g.evaluate('r1.name'); await g.click('#prev'); ok(n1 != n0 and await g.evaluate('r1.name') == n0, nm + ': previous/next', n1)
            await g.click('#rand'); ok(await g.evaluate('r1.name') not in (n0, n1) and await peak() > .02, nm + ': master random', await g.evaluate('r1.name'))
            await g.click('#pn'); await g.wait_for_timeout(200); await g.screenshot(path=f'{OUT}/{nm}-presets.png'); await g.fill('#pq', 'jungle'); ok(await g.locator('#pl .it').count() == 32, nm + ': search'); await g.locator('#pl .it button').nth(5).click(); await g.click('#dP [data-x]'); ok(await peak() > .05, nm + ': preset from list', await g.evaluate('r1.name'))
            if nm == 'desktop':
                for d, dy in (('bpm', -40), ('mtune', 30)):
                    a = await g.evaluate(f'r1.P[r1.M.{d}]'); q = await g.locator(f'[data-num={d}]').bounding_box(); x, y = q['x'] + 20, q['y'] + 20; await g.mouse.move(x, y); await g.mouse.down(); await g.mouse.move(x, y + dy, steps=5); await g.mouse.up(); ok(await g.evaluate(f'r1.P[r1.M.{d}]') != a, 'Master ' + d, f"{a} -> {await g.evaluate(f'r1.P[r1.M.{d}]')}")
                t = await g.evaluate('r1.P[r1.M.mtune]'); await g.click('#keep'); q = await g.evaluate('r1.P[r1.M.bpm]'); await g.click('#next'); ok(await g.evaluate('r1.P[r1.M.mtune]') == t and await g.evaluate('r1.P[r1.M.bpm]') == q, 'Tune stays, Keep holds BPM'); await g.click('#keep')
                a = await g.evaluate('r1.S[r1.G.at(r1.P[r1.M.pat],1,3)]'); await g.locator('.row').nth(1).locator('.steps button').nth(3).click(); z = await g.evaluate('r1.S[r1.G.at(r1.P[r1.M.pat],1,3)]'); ok(bool(a) != bool(z), 'Step click', f'{a} -> {z}')
                if not z: await g.locator('.row').nth(1).locator('.steps button').nth(3).click()
                for l in ('chance', 'sub', 'time', 'cond', 'note', 'vel'):
                    await g.click(f'#tabs [data-l={l}]'); q = await g.locator('#vals > div').nth(3).bounding_box(); a = await g.evaluate('Array.from(r1.S.slice(r1.G.at(r1.P[r1.M.pat],1,3),r1.G.at(r1.P[r1.M.pat],1,4))).join()'); await g.mouse.click(q['x'] + 8, q['y'] + 18); ok(await g.evaluate('Array.from(r1.S.slice(r1.G.at(r1.P[r1.M.pat],1,3),r1.G.at(r1.P[r1.M.pat],1,4))).join()') != a, 'Lane ' + l)
                await g.click('#lock'); await g.locator('.row').nth(1).locator('.steps button').nth(3).click(); await g.evaluate("document.querySelector('.kn[data-id=cut]').scrollIntoView({block:'center'})"); q = await g.locator('.kn[data-id=cut]').bounding_box(); a = await g.evaluate('r1.P[r1.G.NTP+r1.T.cut]'); await g.mouse.move(q['x'] + 20, q['y'] + 20); await g.mouse.down(); await g.mouse.move(q['x'] + 20, q['y'] + 90, steps=5); await g.mouse.up(); ok(await g.evaluate('r1.G.getLock(r1.S,r1.G.at(r1.P[r1.M.pat],1,3),r1.T.cut)') is not None and await g.evaluate('r1.P[r1.G.NTP+r1.T.cut]') == a, 'Step lock'); await g.screenshot(path=f'{OUT}/lock.png'); await g.click('#lock')
                for i in range(await g.locator('.die').count()):
                    a = await g.evaluate('Array.from(r1.P).join()+r1.smp.join()+Array.from(r1.S).join("")'); await g.locator('.die').nth(i).click(); await g.wait_for_timeout(80); ok(await g.evaluate('Array.from(r1.P).join()+r1.smp.join()+Array.from(r1.S).join("")') != a, 'Dice', await g.locator('.die').nth(i).get_attribute('title'))
                ok(await g.evaluate("getComputedStyle(document.body).backgroundColor") == 'rgb(19, 16, 29)', 'Dark by default')
                for k, sid, sw in ((0, 'sdly', 'dsw'), (1, 'srev', 'rsw')):
                    e = g.locator('.sends').nth(k).locator('button').nth(0)
                    if await e.get_attribute('aria-pressed') == 'true': await e.click()
                    ok(await e.get_attribute('aria-pressed') == 'false', sid + ' button off for BD'); await e.click(); ok(await e.get_attribute('aria-pressed') == 'true' and await g.evaluate(f'r1.P[r1.T.{sid}]') > .1 and await g.evaluate(f'r1.P[r1.M.{sw}0]') == 1, sid + ' button on'); await e.click(); ok(await g.evaluate(f'r1.P[r1.M.{sw}0]') == 0, sid + ' off again')
                e = g.locator('.kn[data-id=dtime]'); a = await e.locator('u').inner_text(); await e.focus(); await g.keyboard.press('ArrowUp'); z = await e.locator('u').inner_text(); ok(a != z and '/' in z, 'Delay time in note values', f'{a} -> {z}'); await g.click('text="Sync"'); a = await e.locator('u').inner_text(); await e.focus(); await g.keyboard.press('ArrowUp'); z = await e.locator('u').inner_text(); ok('ms' in a and 'ms' in z and a != z, 'Delay time free', f'{a} -> {z}'); await g.click('text="Sync"')
                e = g.locator('.kn[data-id=rsize]'); a = await e.locator('u').inner_text(); await e.focus(); await g.keyboard.press('ArrowUp'); ok(a.endswith(' s') and await e.locator('u').inner_text() != '', 'Reverb time in seconds', a)
                a = await g.locator('.snd button').nth(1).inner_text(); await g.locator('.snd button').nth(2).click(); n2 = await g.locator('.snd button').nth(1).inner_text(); await g.locator('.snd button').nth(2).click(); ok(len({a, n2, await g.locator('.snd button').nth(1).inner_text()}) == 3, 'Step through sounds', n2)
                n = await g.evaluate("(()=>{const c={};r1.G.TAB.fac.forEach(f=>c[f.cat]=(c[f.cat]||0)+1);return c})()"); ok(all(v >= 30 for k, v in n.items() if k != 'Loops'), 'At least 30 samples per group', n)
                await g.click('#sett'); await g.click('#cf [data-v=light]'); await g.screenshot(path=f'{OUT}/light.png'); ok(await g.evaluate("getComputedStyle(document.body).backgroundColor") == 'rgb(213, 210, 224)', 'Light look'); await g.click('#dC [data-x]'); await g.wait_for_timeout(500); await g.reload(); await g.wait_for_function('window.r1ready'); ok(await g.evaluate("document.documentElement.dataset.look") == 'light', 'Look is remembered'); await g.click('#sett'); await g.click('#cf [data-v=dark]'); await g.click('#dC [data-x]'); await g.click('#play')
                a = await g.evaluate('r1.name'); await g.click('#rand'); await g.click('#undo'); ok(await g.evaluate('r1.name') == a, 'Undo'); await g.click('#redo'); ok(await g.evaluate('r1.name') != a, 'Redo')
                await g.click('.snap button >> nth=0'); await g.click('text=Random Target'); q = await g.locator('.sl').bounding_box(); await g.mouse.click(q['x'] + q['width'] * .7, q['y'] + 10); ok(await g.evaluate('r1.P[r1.M.morph]') > .6 and await peak() > .02, 'Morph'); await g.click('.snap button >> nth=0')
                await g.click('#imp'); 
                await g.set_input_files('#file', '/tmp/My Tone.wav'); await g.wait_for_timeout(600); ok(await g.evaluate('r1.lib.length') == 1, 'Import a sample')
                await g.click('text=Choose Sample') if await g.locator('text=Choose Sample').count() else await g.locator('.pair button').first.click(); await g.locator('#sc button', has_text='Imported').click(); await g.locator('#sl .it button').first.click(); await g.wait_for_timeout(200); await g.screenshot(path=f'{OUT}/library.png'); ref = await g.evaluate('r1.smp.filter(x=>String(x).startsWith("u:")).length'); ok(ref == 1, 'Own sample on the track'); await g.locator('#sl .it button', has_text='Edit').click(); await g.fill('#nV', 'Renamed Tone'); await g.fill('#nF', 'Tones'); await g.click('#nGo'); await g.click('#sf >> text=Sounds'); await g.locator('#sl .it button').nth(7).click(); await g.click('#dS [data-x]')
                await g.click('#save'); await g.fill('#nV', 'My Beat'); await g.click('#nGo'); await g.wait_for_timeout(800); mem = await g.evaluate('Array.from(r1.S).join("")'); await g.reload(); await g.wait_for_function('window.r1ready'); ok(await g.evaluate('r1.user.length') == 1 and await g.evaluate('r1.name') == 'My Beat' and await g.evaluate('Array.from(r1.S).join("")') == mem, 'Own preset and session survive reload'); ok(await g.evaluate('r1.lib[0].name+r1.lib[0].folder') == 'Renamed ToneTones', 'Sample library survives reload')
                await g.click('#next'); await g.select_option('#xBars', '2'); bpm = await g.evaluate('r1.P[r1.M.bpm]')
                async with g.expect_download() as d: await g.click('#xMix')
                f = OUT + '/mix.wav'; await (await d.value).save_as(f); x = wave.open(f); ok(abs(x.getnframes() - 480 / bpm * 44100) < 2 and x.getsampwidth() == 3, 'Mix export', (await d.value).suggested_filename)
                async with g.expect_download(timeout=60000) as d: await g.click('#xStems')
                f = OUT + '/stems.zip'; await (await d.value).save_as(f); z = zipfile.ZipFile(f); ok(z.testzip() is None and len(z.namelist()) > 3, 'All stems', len(z.namelist())); print('      ', z.namelist()[:3])
                async with g.expect_download() as d: await g.locator('#xT button').nth(0).click()
                ok('01 BD' in (await d.value).suggested_filename, 'Single stem', (await d.value).suggested_filename)
                async with g.expect_download() as d: await g.click('#xMidi')
                f = OUT + '/x.mid'; await (await d.value).save_as(f); ok(open(f, 'rb').read(4) == b'MThd', 'MIDI export')
                await g.click('#xOpt'); await g.wait_for_timeout(150); await g.screenshot(path=f'{OUT}/export.png'); await g.click('#dX [data-x]')
            await g.click('#clear'); await g.wait_for_timeout(200); ok(not er, nm + ': no errors', er[:3]); await c.close()
        await b.close()
    print(f'{bad} failed' if bad else 'All good'); sys.exit(bad > 0)
asyncio.run(main())
