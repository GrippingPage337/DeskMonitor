// DeskMonitor's other pages. Device inputs stay local to this demo.
const limit=(v,a,b)=>Math.min(b,Math.max(a,v)),wrap=(i,n)=>(i%n+n)%n;
const tracks=[['Desert Static','Night Drive Club'],['Mile Marker 87','East Valley'],['After Hours','Copper State']];
const lamps=[{name:'Desk',on:true,level:75,rssi:-51},{name:'Bedside',on:false,level:45,rssi:-62},{name:'Window',on:true,level:30,rssi:-74}];
let network='Home Wi-Fi';
const online=i=>!(network==='Window offline'&&i===2);
const habits=['Workout','Read 20m','Fusion','Study'],points=[25,15,50,30];
let weekly=[5,0,0,0,0,0,0],prefs=[100,5,1,1,1];
let menu=false,lock=false,row=0,edit=false,wait=null,moonNext=false,connected=true;
let playing=true,track=0,volume=42,progress=64,job='Printing';
const weekScore=()=>weekly.reduce((sum,mask)=>sum+points.reduce((v,n,i)=>v+((mask>>i)&1)*n,0)+(mask===15?50:0),0);
const plannerIndex=()=>day-(minute<180?1:0);
const settingsLabels=['Brightness','Idle dim','Go home','Pin Drive','Trip miles','Save & exit'];
try{
 const saved=JSON.parse(localStorage.getItem('desk-v2')||'null');
 if(saved?.weekly?.length===7 && saved.weekly.every(n=>Number.isInteger(n)&&n>=0&&n<16))weekly=saved.weekly;
 if(saved?.prefs?.length===5&&saved.prefs.every((n,i)=>Number.isInteger(n)&&n>=(i===0?5:0)&&n<=[100,30,30,1,1][i]))prefs=saved.prefs;
}catch{}
function savePrefs(){try{localStorage.setItem('desk-v2',JSON.stringify({weekly,prefs}))}catch{}}
function cycle(plus=0){
 const utc=Date.UTC(2026,11,21+day+plus,7, minute);
 return wrap((utc-947182440000)/(86400000*29.53059),1)
}
function disk(x,y,r,phase,shade){
 const lit=(1-Math.cos(2*Math.PI*phase))/2;
 for(let j=-r;j<=r;j++){
  const half=Math.floor(Math.sqrt(r*r-j*j)),w=Math.round((2*half+1)*lit);
  box(x-half,y+j,2*half+1,1,shade);
  if(w)box(phase<.5?x+half-w+1:x-half,y+j,w,1,1)
 }
}
function meter(x,y,w,h,level,color=3){
 box(x,y,w,h,5);box(x,y,Math.round(w*level/100),h,color)
}
function help(line){box(0,211,320,29,5);txt(line,160,219,12,1,'center')}
function settings(){
 txt('SETTINGS',12,10,18,2);txt(edit?'EDIT':'SELECT',308,11,14,3,'right');
 box(12,36,296,2,5);
 settingsLabels.forEach((s,i)=>{
  let y=47+i*27;
  if(i===row)box(6,y-5,308,25,edit?'#694d6b':5);
  txt(s,13,y,16,row===i?6:1);
  if(i<5)txt(i===0?prefs[0]+'%':i<3?(prefs[i]?prefs[i]+' min':'Off'):(prefs[i]?'On':'Off'),305,y,16,3,'right');
 });
 help(edit?'Turn to change   Press to finish':'Press to edit   K0 saves and exits')
}
function extras(f){
 if(page===5&&!connected){
  txt('USB offline',160,90,23,4,'center');txt('Reconnect the PC companion',160,125,14,2,'center');return
 }
 if(page===5){
  txt(playing?'▶ PLAYING':'Ⅱ PAUSED',13,49,13,playing?3:2);
  txt(lock?'LOCKED':'BROWSE',306,49,13,6,'right');
  for(let i=0;i<42;i++){
   const h=playing?4+Math.round(25*Math.abs(Math.sin(.18*f+i*.43)*Math.cos(.075*f+i*.4))):3;
   box(14+i*7,101-h,4,h,i%4?3:2)
  }
  txt(tracks[track][0],13,112,23);
  txt(tracks[track][1],13,141,15,4);
  txt('VOLUME   '+volume+'%',13,169,13,3);meter(13,190,294,8,volume);
  help(lock?'Turn volume   1x play/pause   2x next':'K0 locks the knob to audio')
 }else if(page===6){
  const phase=cycle(moonNext?7:0),light=Math.round(50*(1-Math.cos(2*Math.PI*phase)));
  const name=['New moon','Waxing crescent','First quarter','Waxing gibbous','Full moon','Waning gibbous','Last quarter','Waning crescent'][Math.round(phase*8)%8];
  for(let i=0;i<55;i++){let x=8+i*83%298,y=41+i*53%107;box(x,y,i%7?1:3,1,i%5?4:1);if(i%7===0)box(x+1,y-1,1,3,1)}
  disk(160,96,47,phase,5);
  txt(name,160,153,20,1,'center');
  txt(light+'% lit   /   Full in ~'+((phase<=.5?.5-phase:1.5-phase)*29.53059).toFixed(1)+' days',160,181,14,4,'center');
  help(moonNext?'In 7 days   /   K0 returns to today':'Today   /   K0 previews next week')
 }else if(page===7){
  if(job==='Offline'){txt('Q2 offline',160,100,23,4,'center');help('K0 retries');return}
  txt(job.toUpperCase(),13,54,20,job==='Paused'?6:3);
  txt('DeskMonitor_shell.gcode',13,83,15,4);
  txt(Math.floor(progress)+'%',12,110,34);
  txt(job==='Printing'?'~'+dur(Math.ceil((100-progress)*2.5))+' left':job==='Complete'?'Cooling down':'On hold',306,119,16,2,'right');
  meter(13,153,294,10,progress);
  txt(job==='Complete'?'Nozzle 54°C    Bed 38°C':'Nozzle 220°C    Bed 60°C',13,177,16);
  help('Read only   /   K0 refreshes')
 }else if(page===8){
  let pd=plannerIndex(),total=weekScore();
  txt(total+' XP this week',12,48,13,2);
  [...'MTWTFSS'].forEach((s,i)=>txt(s,149+i*24,48,13,i===pd?6:4,'center'));
  habits.forEach((name,h)=>{
   let y=70+h*25;
   if(lock&&row===h)box(5,y-4,310,25,5);
   txt(name,11,y+1,15,lock&&row===h?6:1);txt('+'+points[h],109,y+2,12,2);
   weekly.forEach((m,i)=>{
    let x=141+i*24,on=m&(1<<h);
    if(i===pd)box(x-2,y-2,20,20,6);
    box(x,y,16,16,on?3:'#354364');
    if(on){for(let j=0;j<4;j++)box(x+3+j,y+7+j,2,2,0);for(let j=0;j<7;j++)box(x+6+j,y+10-j,2,2,0)}
   })
  });
  txt('Trip '+Math.floor(total/100)+' mi    '+total%100+'/100 XP',12,174,14);
  meter(12,194,296,7,total%100,2);
  help(lock?'Turn to select   Press to check   K0 exit':'K0 checks in  /  All four earn +50 XP')
 }else if(page===9){
  txt('KL135  /  '+(network==='ESP32 hotspot'?'ESP32 HOTSPOT':'LOCAL WI-FI'),12,45,12,3);
  txt('dBm',219,45,12,4,'center');
  lamps.forEach(({name,on,level,rssi},i)=>{
   let y=69+48*i,sel=lock&&row===i;
   if(sel)box(6,y-10,308,47,5);
   circle(22,y+8,7,on&&online(i)?6:4);box(19,y+15,7,4,4);
   txt(name,43,y,18,sel?6:1);
   if(!online(i)){txt('Offline',304,y,16,2,'right');return}
   const dbm=network==='ESP32 hotspot'?[-42,-48,-58][i]:rssi;
   txt(String(dbm),219,y+3,14,dbm< -70?2:4,'center');
   txt(on?(level<0?'ON':level+'%'):'OFF',304,y,18,on?3:4,'right');
   if(level>=0){box(43,y+25,259,6,'#414d69');if(on)box(43,y+25,Math.round(259*level/100),6,sel&&edit?3:2)}
  });
  help(!lock?'K0 selects a light':edit?'Turn to dim   Press back   K0 exit':'Turn select   1x power   2x dim   K0 exit')
 }
}
