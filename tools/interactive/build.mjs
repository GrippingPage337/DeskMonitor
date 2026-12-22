// Node 18+. Build a local single-file simulator using the actual parser and truck sprite.
import {readFileSync as read,writeFileSync as write} from 'node:fs';
import {fileURLToPath} from 'node:url';
process.chdir(fileURLToPath(new URL('.',import.meta.url)));
const src=f=>read(f,'utf8'), fw='../../firmware/DeskMonitor/';
const car=src(fw+'art.cpp').split('SUBURBAN[] = {')[1].split('};')[0].match(/[.0-9a-v]{125}/g);
if(car?.length!==44)throw Error("Truck dimensions");
const colors=src(fw+'palette.cpp').match(/0x[0-9A-F]{6}/gi).map(x=>'#'+x.slice(2));
const parser=src('../../backend/Code.gs').split('var DAY_NAMES =')[1].split('function isoToMinutes')[0];
const js='const truck='+JSON.stringify(car)+',colors='+JSON.stringify(colors)+';\nvar DAY_NAMES ='+parser+'\n'+src('demo.js')+'\n'+src('widgets.js')+'\n'+src('controls.js');
write('DeskMonitor.html',src('template.html').replace('/*APP*/',()=>js));
