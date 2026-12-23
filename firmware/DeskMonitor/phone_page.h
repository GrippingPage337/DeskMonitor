#pragma once
static const char PHONE_PAGE[] PROGMEM=R"phone(<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<title>Desert Drive</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#101417;color:#f7f1e8;font:16px system-ui}main{margin:auto;max-width:530px;padding:22px 16px 42px}header,.line,nav{display:flex;align-items:center;justify-content:space-between;gap:8px}h1{font-size:22px;letter-spacing:-1px;margin:0}small,footer{color:#a4b4b6;font:12px ui-monospace,monospace;line-height:1.8}#live{color:#f6a569}#live.on{color:#88d8ad}section{padding:10px;background:#262d32;box-shadow:0 4px 0 #06090b;border:1px solid #424b51;border-radius:20px;margin:18px 0}canvas{display:block;width:100%;image-rendering:pixelated;background:black;border-radius:10px;touch-action:pan-y}button{font:600 16px system-ui;border:1px solid #424b51;background:#252d31;color:inherit;border-radius:14px;min-height:50px;touch-action:manipulation;flex:1}button:active{background:#50646c}nav{margin:12px 0}#press{flex:1.8;background:#f9ae72;color:#231707}#press:active{background:#ec8646}.line{border-top:1px solid #323b42;padding:10px 0;font-size:14px}footer{margin:18px 0}#hint{color:#d2dadb;font-size:14px;line-height:1.5;min-height:43px}#peer{color:#92dcbf}
</style>
<main><header><h1>Desert Drive</h1><small id="live">Connecting…</small></header>
<section><canvas width="320" height="240" aria-label="Live DeskMonitor screen"></canvas></section>
<header><b id="page">DeskMonitor</b><small id="light"></small></header>
<nav><button data-key="left" aria-label="Turn left">−</button><button id="press" data-key="press">Knob</button><button data-key="right" aria-label="Turn right">+</button><button data-key="k0">K0</button></nav>
<nav><button data-key="top">Sleep / wake</button><button data-key="settings">Settings</button></nav>
<p id="hint">Swipe the display or tap − and + to browse.</p>
<div class="line">S3 <small id="host">Waiting</small></div>
<div class="line">Classic ESP32 <small id="peer">Waiting</small></div>
<div class="line">Home Wi-Fi <small id="wifi">Waiting</small></div>
<footer>Press BOOT briefly on the running classic board to turn the knob one step. ↔ confirms two-way contact. The packet count should rise every second.</footer>
</main>
<script>
const $=id=>document.getElementById(id), canvas=document.querySelector('canvas'),ctx=canvas.getContext('2d'),img=ctx.createImageData(320,240)
const names=['Today','Week','Weather','Drive','Week / Print','Spotify','Weather / Moon','QIDI Q2','Habits','Lights']
const tips={1:'Press the knob for Print. K0 switches weeks.',2:'Press the knob for Moon phase.',4:'Press the knob to return. Physical printing is disabled.',5:'K0 locks audio. Use − / + for volume. Tap the knob once to play or pause, twice to skip.',6:'K0 switches between today and next week.',8:'K0 locks the list. Turn to select and press to check in.',9:'K0 locks lights. Press to toggle or double press to dim.'}
function draw(bytes){
 let i=0
 if(bytes.length%4)throw Error()
 for(let j=0;j<bytes.length;j+=4){
  for(let k=0;k<bytes[j];k++){img.data[i++]=bytes[j+1];img.data[i++]=bytes[j+2];img.data[i++]=bytes[j+3];img.data[i++]=255}
 }
 if(i!==img.data.length)throw Error()
 ctx.putImageData(img,0,0)
}
let pending=Promise.resolve(),start
async function get(path,opt){
 const abort=new AbortController(),timeout=setTimeout(()=>abort.abort(),4000)
 try{const r=await fetch(path,{...opt,signal:abort.signal});if(!r.ok)throw Error();return [r.headers.get('X-Desk'),new Uint8Array(await r.arrayBuffer())]}finally{clearTimeout(timeout)}
}
function key(body){
 const when=Date.now()
 pending=pending.then(()=>{if(Date.now()-when<800)return get('/key',{method:'POST',headers:{'X-Desk-Key':'1'},body})}).catch(()=>{$('hint').textContent='Input failed. Check the hotspot.'})
}
document.querySelectorAll('button').forEach(b=>b.onclick=()=>key(b.dataset.key))
canvas.ontouchstart=e=>start=e.touches[0].clientX
canvas.ontouchend=e=>{let dx=e.changedTouches[0].clientX-start;if(Math.abs(dx)>45)key(dx<0?'right':'left')}
async function loop(){
 try{
 if(document.hidden)return
 await pending
 const [header,pixels]=await get('/frame'), [p,b,w,a,s,h,c,m,r,ack]=header.split(',').map(Number)
 if(b)draw(pixels);else ctx.clearRect(0,0,320,240)
 canvas.style.opacity=b/100
 $('light').textContent=b?b+'%':'Blackout'
 $('live').textContent='● LIVE';$('live').className='on'
 $('host').textContent=Math.round(m/1024)+' KB free'
 $('peer').textContent=a?(ack?'↔ ':'→ ')+'#'+s+' · '+r+' dBm · '+Math.round(h/1024)+' KB':'Offline'
 $('wifi').textContent=w?'Connected':'Local only'
 $('page').textContent=names[p]
 $('hint').textContent=b?(tips[p]||'Swipe to browse. In Settings turn to select, press to edit and tap K0 to exit.'):'Tap Sleep / wake to restore the display.'
 }catch(e){$('live').textContent='Reconnecting…';$('live').className='';$('peer').textContent=$('host').textContent=$('wifi').textContent='Unknown';canvas.style.opacity=.25}
 finally{setTimeout(loop,document.hidden?900:115)}
}
key('time='+Math.floor(Date.now()/1000));loop()
</script></html>)phone";
