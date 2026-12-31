import fs from 'node:fs'; import path from 'node:path'; import { fileURLToPath } from 'node:url';
const root = path.join(path.dirname(fileURLToPath(import.meta.url)), '..');
const { Core, Recipes } = new Function(fs.readFileSync(root + '/Web/core.js', 'utf8') + fs.readFileSync(root + '/Web/recipes.js', 'utf8') + ';return {Core,Recipes}')();
const mod = new WebAssembly.Module(fs.readFileSync(root + '/build-web/core.wasm'));
const core = new Core(mod, 44100, 1024), spec = core.spec(); Recipes.setup(spec.params);
export { root, Core, Recipes, mod, core, spec };
