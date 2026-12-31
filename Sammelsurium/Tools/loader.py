#!/usr/bin/env python3
"""Writes the static loader: Cardinal's plugins.cpp without file access, plus the extra collections."""
import json,re,sys,os
SRC,OUT=sys.argv[1],sys.argv[2]
HERE=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
over=json.load(open(HERE+'/Tools/overrides.json'))
PL=SRC+'/Cardinal/plugins'
s=open(PL+'/plugins.cpp').read()
drop={'Cardinal':'// Cardinal (built-in)','HamptonHarmonics':'// Hampton Harmonics','sonusmodular':'// sonusmodular','surgext':'// surgext','unless_modules':'// unless_modules','ExpertSleepersEncoders':'// ExpertSleepers-Encoders'}
drop.update(over.get('drop_loader',{}))
end=s.index('// known terminal modules')
top,rest=s[:end],s[end:]
for fn,h in drop.items():
    i=top.index('\n'+h+'\n')+1; j=re.search(r'\n\n// (?!NOTE|#)',top[i+3:]); j=i+3+j.start() if j else len(top)
    top=top[:i]+top[j:]
    rest=re.sub(r'static void initStatic__%s\(\)\n\{.*?\n\}\n'%fn,'',rest,flags=re.S)
    rest=rest.replace('    initStatic__%s();\n'%fn,'')
rest=re.sub(r'    // surgext\n    \{\n.*?\n    \}\n','',rest,flags=re.S)
a=rest.index('        const std::string manifestFilename'); b=rest.index('        std::string version;',a)
rest=rest[:a]+'''        json_error_t error;
        const char* mf = sam_manifest(name);
        if (!mf || (rootJ = json_loads(mf, 0, &error)) == nullptr) { d_stderr2("no manifest: %s", name); return; }

'''+rest[b:]
for l in over.get('drop_models',[]): rest=re.sub(r'\n\s*p->addModel\(%s\);'%l,'',rest)
rest=rest.replace('static void initStatic__Fundamental()','void initExtras();\nstatic void initStatic__Fundamental()',1)
rest=rest.replace('    INFO("Have %u modules','    initExtras();\n    INFO("Have %u modules')
top='const char* sam_manifest(const char* name);\n'+top
top=re.sub(r'(#include "rackwindows/)',r'#undef near\n#undef far\n#undef small\n#undef interface\n#undef pi\n#undef IN\n#undef OUT\n\1',top)
used=set(re.findall(r'spl\(p, "([^"]+)"\)',rest))
man={}
def mini(path):
    j=json.load(open(path,encoding='utf-8'))
    return json.dumps({'slug':j['slug'],'name':j.get('name') or j['slug'],'version':'2.0','modules':[{'slug':m['slug'],'name':m.get('name') or m['slug']} for m in j['modules']]},ensure_ascii=True,separators=(',',':'))
for u in used: man[u]=mini(f'{PL}/{u}/plugin.json')
ex='#include "rack.hpp"\n#include "plugin.hpp"\nusing namespace rack;\nconst char* sam_manifest(const char* name);\nstruct SamNone : CardinalPluginModelHelper { SamNone() { slug = "-none-"; } engine::Module* createModule() override { return nullptr; } app::ModuleWidget* createModuleWidget(engine::Module*) override { return nullptr; } };\n'
body='';calls=''
for n,p in over['extras'].items():
    root=SRC+'/extra/'+p['dir']; j=json.load(open(root+'/plugin.json',encoding='utf-8')); man[n]=mini(root+'/plugin.json')
    if p.get('models'):
        ex+=f'plugin::Plugin* pluginInstance__{n};\n'+''.join(f'extern plugin::Model* {m};\n' for m in p['models'])+f'void init__{n}(plugin::Plugin* p) {{ pluginInstance__{n} = p; '+' '.join(f'p->addModel({m});' for m in p['models'])+' }\n'
        calls+=f'  load("{n}", init__{n});\n'; continue
    for m in p.get('dummies',[]): ex+=f'plugin::Model* {m} = new SamNone;\n'
    ex+=f'extern plugin::Plugin* pluginInstance__{n};\nextern "C" void init__{n}(plugin::Plugin*);\n'
    calls+=f'  load("{n}", init__{n});\n'
ex+='''static void load(const char* n, void (*f)(plugin::Plugin*)) {
  plugin::Plugin* p = new plugin::Plugin; json_error_t e; json_t* j = json_loads(sam_manifest(n), 0, &e);
  p->path = asset::pluginPath(n); p->fromJson(j); f(p); p->models.remove_if([](plugin::Model* m) { return m->slug == "-none-"; }); json_t* a = json_object_get(j, "modules"); size_t i; json_t* v; json_array_foreach(a, i, v) { for (auto* m : p->models) if (m->slug == json_string_value(json_object_get(v, "slug"))) m->name = json_string_value(json_object_get(v, "name")); } for (auto* m : p->models) if (m->name.empty()) m->name = m->slug; json_decref(j); plugin::plugins.push_back(p); }
extern void initNative(plugin::Plugin*);
'''.replace('asset::pluginPath(n)','std::string("/res/") + n')
ex+='namespace rack { namespace plugin { void initExtras() {\n'+calls+'''  Plugin* p = new Plugin; p->slug = "Sammelsurium"; p->name = "Sammelsurium"; p->version = "2.0"; initNative(p); for (Model* m : p->models) { m->plugin = p; if (m->name.empty()) m->name = m->slug; } plugins.push_back(p);
}}}
'''
def lit(t): return '\n'.join('"'+t[i:i+900].replace('\\','\\\\').replace('"','\\"')+'"' for i in range(0,len(t),900))
ex+='#include <cstring>\nconst char* sam_manifest(const char* n) {\n'+'\n'.join(f'  if (!strcmp(n, "{k}")) return {lit(v)};' for k,v in sorted(man.items()))+'\n  return nullptr;\n}\n'
os.makedirs(OUT,exist_ok=True)
def wr(p,t):
    if not os.path.exists(p) or open(p).read()!=t: open(p,'w').write(t)
wr(OUT+'/loader_plugins.cpp',top+rest); wr(OUT+'/loader_extras.cpp',ex)
print(len(used),'collections')
