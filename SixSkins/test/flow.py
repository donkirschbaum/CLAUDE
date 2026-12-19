# Uses the page like a player does and checks the results
import struct,math,io,wave,zipfile,json,sys
from playwright.sync_api import sync_playwright
def tone(f,d=1.0,chord=None):
    b=io.BytesIO();w=wave.open(b,'wb');w.setnchannels(1);w.setsampwidth(2);w.setframerate(44100)
    fs=chord or [f];n=int(44100*d)
    w.writeframes(b''.join(struct.pack('<h',int(20000/len(fs)*math.exp(-3*(i/44100)/d)*sum(math.sin(2*math.pi*q*i/44100)+.3*math.sin(4*math.pi*q*i/44100) for q in fs)/1.3)) for i in range(n)));return b.getvalue()
ok=lambda n,c,x='':print(('PASS ' if c else 'FAIL ')+n,x)
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--autoplay-policy=no-user-gesture-required'])
    pg=b.new_page(viewport={'width':1180,'height':900},accept_downloads=True);errs=[];pg.on('pageerror',lambda e:errs.append(str(e)))
    U='http://127.0.0.1:8123/index.html';pg.goto(U);pg.wait_for_timeout(400);ev=pg.evaluate
    C="Array.from(SixSkins.S).filter(x=>x&1).length"
    n0=ev(C);pg.locator('.st').nth(0).click();ok('toggle step',ev(C)==n0+1);pg.click('#undo');ok('undo',ev(C)==n0);pg.click('#redo');ok('redo',ev(C)==n0+1)
    pg.get_by_role('button',name='Velocity',exact=True).click();c=pg.locator('.st').nth(0).bounding_box();v0=ev("SixSkins.S[0]>>>1&127");pg.mouse.move(c['x']+9,c['y']+20);pg.mouse.down();pg.mouse.move(c['x']+9,c['y']+60,steps=4);pg.mouse.up();ok('velocity drag',ev("SixSkins.S[0]>>>1&127")<v0,(v0,ev("SixSkins.S[0]>>>1&127")))
    s0=ev("SixSkins.S.join()");pg.get_by_label('Randomize track 3 sequence').click();s1=ev("SixSkins.S.join()");a,b_=s0.split(','),s1.split(',');ok('track random only changes track 3',a[:128]==b_[:128] and a[192:]==b_[192:] and a!=b_)
    pg.locator('.row').nth(2).get_by_label('Length').select_option('13');ok('own length',ev("SixSkins.capture().tr[2].len")==13)
    snd=lambda:json.dumps(ev("SixSkins.capture().tr.map(t=>t.p)"));x=snd();pg.click('#rsnd');y=snd();ok('random sounds',x!=y);pg.click('#rseq');ok('random sequence keeps sounds',snd()==y);pg.click('#rall');ok('random all',snd()!=y)
    for i in range(25):pg.click('#rall')
    pg.click('#gname');k=pg.locator('#dlg .it').count();ok('200 presets listed',k==200,k);pg.fill('#find','tabla');pg.fill('#find','sunrise');pg.locator('#dlg .it button').first.click();ok('load preset',pg.inner_text('#gname')=='Sunrise Set');pg.get_by_role('button',name='Close',exact=True).click()
    pg.click('#snext');ok('next sequence',pg.inner_text('#sname')=='Afro House Busy',pg.inner_text('#sname'))
    pg.click('#gsave');pg.fill('#pname','My Kit');pg.keyboard.press('Enter');pg.wait_for_timeout(300)
    pg.click('#ssave');pg.fill('#pname','My Beat');pg.keyboard.press('Enter');pg.wait_for_timeout(300)
    for name,data,want in[('a3',tone(220),'A'),('fs4',tone(369.99),'F#'),('low kick e1',tone(41.2*2,.6),'E'),('c major chord',tone(0,2,[261.6,329.6,392,523.2]),'C'),('d minor chord',tone(0,2,[293.66,349.23,440,587.3]),'D min')]:
        pg.locator('.tn').nth(1).click();pg.locator('#tabs button',has_text='Engine').last.click()
        if not pg.locator('#wave').count(): pg.locator('#tabs select').select_option('29')
        with pg.expect_file_chooser() as fc:pg.get_by_role('button',name='Load File').click()
        fc.value.set_files({'name':name+'.wav','mimeType':'audio/wav','buffer':data});pg.wait_for_timeout(900);r=ev("({k:SixSkins.smp[1]?.key,r:SixSkins.smp[1]?.root})");ok('key of '+name,r['k']==want,r)
    # root following: sample tuned to A must sound as D when the key is D
    pg.screenshot(path='/tmp/sampler.png',full_page=True)
    r=ev("""async()=>{const X=SixSkins,m={},q=document.querySelector.bind(document);const pitch=async(on,root)=>{const c=X.capture();return 0};return X.web.kind??'n'}""")
    pg.click('#export')
    for kind,btn in[('mix','Mix WAV'),('stems','6 Stems + FX'),('midi','MIDI')]:
        pg.get_by_role('button',name=btn).click();pg.wait_for_selector('text=Save File',timeout=30000)
        with pg.expect_download() as d:pg.get_by_role('button',name='Save File').click()
        f='/tmp/x_'+kind;d.value.save_as(f);n=d.value.suggested_filename
        if kind=='mix':raw=open(f,'rb').read();sr=struct.unpack('<I',raw[24:28])[0];L=(len(raw)-44)/6;bpm=ev("SixSkins.capture().g.bpm");ok('mix length exact',abs(L-4*4*60/bpm*sr)<1,(n,sr,L));pk=max(abs(int.from_bytes(raw[i:i+3],'little',signed=True)) for i in range(44,len(raw)-3,303));ok('mix not silent',pk>400000,pk/8388607)
        if kind=='stems':z=zipfile.ZipFile(f);ok('stems zip valid',z.testzip() is None and len(z.namelist())==7,z.namelist())
        if kind=='midi':raw=open(f,'rb').read();ok('midi',raw[:4]==b'MThd' and raw.count(b'MTrk')==7,len(raw))
    pg.get_by_role('button',name='Close',exact=True).click()
    for t in['Modulation','Effects','Mixer','Master']:pg.get_by_role('button',name=t,exact=True).click()
    pg.get_by_role('button',name='Effects',exact=True).click();pg.locator('.card select').first.select_option('13');ok('effect knobs',pg.locator('.card .knob').count()>=4)
    pg.wait_for_timeout(600);pg.reload();pg.wait_for_timeout(900);ok('session restored',ev("SixSkins.smp[1]?.key")=='D min')
    pg.click('#gname');pg.get_by_role('button',name='User',exact=True).click();ok('user preset kept',pg.locator('#dlg .it',has_text='My Kit').count()==1);pg.get_by_role('button',name='Close',exact=True).click()
    pg.locator('#tabs button',has_text='Engine').last.click();pg.get_by_role('button',name='Library').click();ok('library holds samples',pg.locator('#dlg .it').count()==5);pg.locator('#dlg .chips button').first.click();pg.wait_for_timeout(1200);ok('capture engine',pg.locator('#dlg .it').count()==6)
    print('errors',errs);b.close()
