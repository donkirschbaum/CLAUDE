#!/usr/bin/env python3
"""Generates a ninja file that compiles the module collection for one target.
   usage: build.py <target> <src-root> <build-dir>
   targets: extract (native, panels included, writes the catalogue) | native | wasm | mingw | mac
"""
import json,os,sys,gzip
target,SRC,OUT=sys.argv[1],os.path.abspath(sys.argv[2]),os.path.abspath(sys.argv[3])
HERE=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CAR=SRC+'/Cardinal'; PL=CAR+'/plugins'; RACK=CAR+'/src/Rack'; EXT=SRC+'/extra'; ENG=HERE+'/Engine'
d=json.load(gzip.open(HERE+'/Tools/sources.json.gz'))
over=json.load(open(HERE+'/Tools/overrides.json'))
T=d['tokens']
extract=target=='extract'
inc=[ENG+('/overlay-extract' if extract else '/overlay'),ENG+'/overlay-common',CAR+'/include',CAR+'/include/simd-compat',CAR+'/dpf/dgl/src/nanovg',CAR+'/dpf/distrho',CAR+'/src',RACK+'/include',RACK+'/include/dsp',RACK+'/dep/filesystem/include',RACK+'/dep/nanosvg/src',RACK+'/dep/oui-blendish',CAR+'/plugins/Bidoo/src/dep/pffft',RACK+'/dep/tinyexpr',RACK+'/dep/simde',RACK+'/dep/osdialog',CAR+'/include/osdialog-stub',RACK+'/dep/glfw/include',SRC+'/jansson/src',SRC+'/jansson-conf',SRC+'/samplerate/include',SRC+'/speexdsp/include']
defs=['SAM_RACK_HELPERS="'+RACK+'/include/helpers.hpp"']+'''BUILDING_PLUGIN_MODULES CARDINAL_SYSDEPS DGL_NAMESPACE=CardinalDGL DISTRHO_NAMESPACE=CardinalDISTRHO DONT_SET_USING_DISTRHO_NAMESPACE HEADLESS NDEBUG NVG_DISABLE_SKIPPING_WHITESPACE SIMDE_ACCURACY_PREFERENCE=0 SIMDE_FAST_CONVERSION_RANGE SIMDE_FAST_MATH SIMDE_FAST_NANS SIMDE_FAST_ROUND_MODE SIMDE_FAST_ROUND_TIES USING_CARDINAL_NOT_RACK PRIVATE= nsvgDelete=nsvgDeleteCardinal nsvgParseFromFile=nsvgParseFromFileCardinal _USE_MATH_DEFINES'''.split()
base=['-w','-pipe','-ffunction-sections','-fdata-sections','-fno-strict-aliasing','-fvisibility=hidden']
fast=['-ffast-math','-fno-finite-math-only']
link=[];ar='ar'
if target=='extract': cc,cxx='gcc','g++'; base+=['-O0','-fPIC','-msse3','-fno-gnu-unique']; defs+=['ARCH_LIN','SAM_EXTRACT']; fast=[]
elif target=='native': cc,cxx='gcc','g++'; base+=['-O2','-fPIC','-msse3','-fno-gnu-unique']; defs+=['ARCH_LIN']
elif target=='mingw':
    cc,cxx='x86_64-w64-mingw32-gcc-posix','x86_64-w64-mingw32-g++-posix'; ar='x86_64-w64-mingw32-ar'
    base+=['-O2','-msse3','-mstackrealign','-Wa,-mbig-obj']; defs+=['ARCH_WIN','_WIN32_WINNT=0x0601','UNICODE','NOMINMAX','__USE_MINGW_ANSI_STDIO=1','SAM_DLL','DISTRHO_OS_WINDOWS']
elif target=='wasm':
    cc,cxx='emcc','em++'; ar='emar'; base+=['-O2','-msimd128','-msse3']; defs+=['ARCH_LIN','DISTRHO_OS_WASM','STATIC_BUILD']
    inc.append(ENG+'/overlay-wasm')
elif target=='mac':
    cc,cxx='clang','clang++'; base+=['-O2','-mmacosx-version-min=11.0','-arch',os.environ.get('ARCH','arm64')]; defs+=['ARCH_MAC']
def q(a): return "'"+a.replace("$","$$")+"'" if any(c in a for c in '()<>"& ;') else a.replace('$','$$')
cf=' '.join(base+fast+[q('-D'+x) for x in defs]+['-I'+x for x in inc])
o=[f'cflags = {cf}',f'''rule cc
  command = cd $dir && {os.environ.get("CCACHE","")} {cc} $in -c -o $out $cflags -std=gnu11 -MMD -MF $out.d $ex
  depfile = $out.d
  deps = gcc
rule cxx
  command = cd $dir && {os.environ.get("CCACHE","")} {cxx} $in -c -o $out $cflags -std=gnu++17 -MMD -MF $out.d $ex
  depfile = $out.d
  deps = gcc
rule res
  command = cd $dir && python3 ../deps/res2c.py $res > $out
rule ar
  command = rm -f $out && {'libtool -static -no_warning_for_no_symbols -o $out -filelist $out.rsp' if target=='mac' else ar+' crs $out @$out.rsp'}
  rspfile = $out.rsp
  rspfile_content = $in_newline
''']
objs=[];os.makedirs(OUT,exist_ok=True)
def add(path,dir,ex=(),name=None):
    obj=f'{OUT}/obj/'+(name or os.path.relpath(path,SRC)).replace('../','')+'.o'
    r='cc' if path.endswith('.c') else 'cxx'
    o.append(f'build {obj}: {r} {path}\n  dir = {dir}\n  ex = '+' '.join(q(e) for e in ex))
    objs.append(obj)
skipd=tuple(over['skip_plugins']); skipf=set(over['skip_files'])
for s,i in d['files']:
    if s.startswith('../build-headless/plugins/') and s.endswith('.bin.c'):
        res=s[len('../build-headless/plugins/'):-len('.bin.c')]; g=f'{OUT}/gen/{res}.c'
        o.append(f'build {g}: res {PL}/{res}\n  res = {res}\n  dir = {PL}'); add(g,PL,(),'plugins/'+res); continue
    if s.startswith(skipd) or s in skipf: continue
    ex=[T[k] for k in d['sets'][i]]
    ex=[e for e in ex if not e.startswith('-std=') or 'gnu11' in e]
    for k,v in over['extra_flags'].items():
        if s.startswith(k): ex+=v
    if target=='mingw' and s.startswith(('BaconPlugs/','JW-Modules/','MockbaModular/')) and s.endswith('.cpp'): ex+=['-include','x86intrin.h'] # windows.h kommt sonst nach den SIMDe-Namen
    if target=='mac' and s.startswith(('MindMeldModular/','stoermelder-packone/')) and s.endswith('.cpp'): ex=[e for e in ex if 'REMOVED_FEATURES' not in e]+['-include',ENG+'/overlay-mac/shuffle.h']
    if target=='wasm' and s.startswith('ValleyAudio/') and s.endswith('.cpp'): ex+=['-include',ENG+'/overlay-wasm/valley_alloc.h']
    add(PL+'/'+s,PL,ex,'plugins/'+s)
for name,p in over['extras'].items():
    root=EXT+'/'+p['dir']
    import glob
    fs=[f for g in p['files'] for f in sorted(glob.glob(root+'/'+g,recursive=True))]
    for f in fs:
        if any(f.endswith(x) for x in p.get('skip',[])): continue
        add(f,root,['-DpluginInstance=pluginInstance__'+name,'-I'+root+'/src']+p.get('flags',[])+(['-Dinit=init__'+name] if b'void init(' in open(f,'rb').read() else []))
r=CAR+'/src'
import glob
rk=[r+'/override/'+x for x in ('blendish.c','minblep.cpp','Engine.cpp','Model.cpp','ModuleWidget.cpp','OpenGlWidget.cpp','Scene.cpp','context.cpp','plugin.cpp')]
rk+=[r+'/AsyncDialog.cpp',r+'/CardinalModuleWidget.cpp',r+'/custom/dep.cpp',r+'/custom/library.cpp',r+'/custom/network.cpp',r+'/custom/osdialog.cpp',RACK+'/dep/osdialog/osdialog.c',RACK+'/dep/tinyexpr/tinyexpr.c']
ign='asset audio common context dep discord gamepad keyboard library logger midi midiloopback network plugin rtaudio rtmidi app/AudioDisplay app/Browser app/MenuBar app/MidiDisplay app/ModuleWidget app/Scene app/TipWindow dsp/minblep engine/Engine plugin/Model widget/OpenGlWidget window/Window'.split()
for f in sorted(glob.glob(RACK+'/src/*.c*')+glob.glob(RACK+'/src/*/*.c*')):
    n=os.path.relpath(f,RACK+'/src')
    if n.rsplit('.',1)[0] in ign or n.startswith('core/'): continue
    rk.append(f)
for f in rk: add(f,r,['-DTE_POW_FROM_RIGHT','-DTE_NAT_LOG'] if f.endswith('tinyexpr.c') else ['-UnsvgDelete','-UnsvgParseFromFile'] if f.endswith('dep.cpp') else [],'rack/'+os.path.relpath(f,r))
for f in glob.glob(SRC+'/jansson/src/*.c'): add(f,SRC,['-DHAVE_CONFIG_H'])
for f in glob.glob(SRC+'/samplerate/src/*.c'): add(f,SRC,['-I'+SRC+'/samplerate-conf','-DHAVE_CONFIG_H'])
add(SRC+'/speexdsp/resample.c',SRC,['-I'+SRC+'/speexdsp/include/speex','-DFLOATING_POINT','-DEXPORT='])
for f in over['pffft']: add(SRC+'/'+f,SRC)
for f in sorted(glob.glob(ENG+'/*.c')+glob.glob(ENG+'/*.cpp')):
    b=os.path.basename(f)
    if b.startswith('extract') and not extract: continue
    add(f,PL,['-UBUILDING_PLUGIN_MODULES'], 'engine/'+b)
for n in ('loader_plugins','loader_extras'): add(OUT+'/loader/'+n+'.cpp',PL,['-I'+PL]+(['-include','x86intrin.h'] if target=='mingw' else []),'engine/'+n+'.cpp')
os.system(f"python3 {HERE}/Tools/loader.py {SRC} {OUT}/loader")
o.append(f'build {OUT}/libsam.a: ar '+' '.join(objs))
open(OUT+'/build.ninja','w').write('\n'.join(o)+'\n'); print(len(objs),'files')
