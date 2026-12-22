function notify(s){$('notice').textContent=s}
function msg(s){toast=s;until=performance.now()+1300;notify(s)}
function info(){
 if(off)return 'Display off. Press the top button to wake.';
 if(dim&&!lock)return 'Touch a control to brighten the screen.';
 if(menu)return edit?'Turn to adjust. Press the knob to finish.':'Turn to select. Press to edit. K0 saves and exits.';
 if(lock){
  if(page===5)return 'Turn for volume. Press once to play or pause and twice to skip.';
  if(page===8)return 'Turn to pick a habit. Press to check or undo it for the highlighted day.';
  if(page===9)return edit?'Turn to dim. Press to go back.':'Turn to select a light. Press once for power or twice to adjust brightness.';
 }
 return hints[page]
}
function update(){
 $('time').textContent=time(minute);$('dial').style.setProperty('--r',angle+'deg');
 document.body.classList.toggle('dark',off);$('power').textContent=off?'☀ Wake':'☾ Sleep';
 $('settings').textContent=menu?'Save & exit':'Settings';
 $('go').textContent=off||dim&&!lock?'Wake screen':menu?'K0 · Save & exit':lock?'K0 · Unlock':
 'K0 · '+['Refresh','Switch week','Refresh','Honk','Print strips','Lock controls',moonNext?'Today':'Next week','Refresh status','Check in','Select light'][page];
 $('hint').textContent=info();$('key').classList.toggle('lit',lock&&!off);
 $('turnLeft').textContent=menu?'−':lock&&page===5?'Vol −':'‹';
 $('turnRight').textContent=menu?'+':lock&&page===5?'Vol +':'›';
 const root=parentOf(page), section=sections[root];
 $('subnav').hidden=off||menu||!section;
 if(section){
  $('subnav').setAttribute('aria-label',pages[root]+' views');
  ['overview','detail'].forEach((id,i)=>{
   $(id).textContent=section.labels[i];
   $(id).setAttribute('aria-pressed',section.views[i]===page)
  })
 }
 const knob=section?(page===root?pages[section.views[1]]:'Back'):'Home';
 $('press').textContent=off?'Wake' :menu?(edit?'Done':row===5?'Save':'Edit'):!lock?knob:page===8?'Check':page===5?(playing?'Pause':'Play'):edit?'Back':'Power';
 $('press').setAttribute('aria-label','Press knob · '+$('press').textContent);
 $('dual').hidden=off||!(lock&&(page===5||page===9&&!edit));
 $('dual').textContent=page===5?'Double press · Next track':'Double press · Dimmer';
 $('link').hidden=menu||off||![5,9].includes(page);
 $('lampSim').hidden=menu||off||page!==9;
 $('link').textContent=connected?'Disconnect sample PC':'Reconnect sample PC';
 $('qsim').hidden=menu||off||page!==7;
 $('mail').hidden=menu||off||![0,1].includes(page);
 $('scenario').hidden=menu||off||![0,1,2,3,6,8].includes(page);
 $('forecast').hidden=![0,2,3].includes(page);
 $('roomSim').hidden=menu||off||page!==2;
 $('roomValue').textContent=roomTemp.toFixed(1)+'°F';$('rhValue').textContent=roomRH+'%';
 $('tip').textContent=off?'Blackout leaves the board powered.':menu?'Brightness changes immediately. Settings are saved in this browser.':
 ['Sample shifts follow the 3 AM cutoff.','Choose the week with K0, then press the knob to preview the strips.','Compare outside weather with sample room readings. Adjust both below.','Change the sky or time to see the road at night, at sunset or in the rain.',next?'Next week’s strips · Dec 28 – Jan 3':'This week’s strips · Dec 21 – 27','Sample tracks only. The hardware uses your Windows media session.','The estimated phase also appears in the Drive sky at night.','Try a completed or paused print. The real widget only reads printer status.','The four habits earn 120 XP plus a 50 XP daily bonus. 100 XP adds one mile.','Try disconnecting the PC. The ESP32 still controls these sample KL135 bulbs. Orange signals are weak.'][page];
 $('label').textContent=off?'Blackout':menu?'Settings':titles[page];
 [...$('nav').children].forEach((e,i)=>{e.classList.toggle('active',!menu&&roots[i]===root);e.setAttribute('aria-pressed',!menu&&roots[i]===root)});
 screenEl.style.filter='brightness('+(dim?Math.min(.18,prefs[0]/300):prefs[0]/100)+')';render()
}
function cancel(){clearTimeout(wait);wait=null}
function reset(){if(menu)savePrefs();cancel();lock=edit=menu=false;row=0;until=0}
function wake(){let was=off||dim&&!lock;if(off)notify('Demo only · No connected devices.');idle=performance.now();off=dim=false;if(was)update();return was}
function sleep(){
 if(off)return wake();
 if($('slip').open)$('slip').close();reset();off=true;dim=false;notify('Screen and backlight off.');update()
}
function openMenu(){
 wake();let open=!menu;reset();menu=open;
 notify(open?'Use the dial to change a setting.':'Saved on this device.');update()
}
function move(i,detents=roots.indexOf(i)-roots.indexOf(parentOf(page))){
 wake();reset();angle+=detents*32;page=i;next=false;moonNext=false;
 notify('Demo only · No connected devices.');update();
 screenEl.animate([{opacity:.42,transform:'scale(.93)'},{opacity:1,transform:'scale(1)'}],{duration:190})
}
function selectView(i){
 const section=sections[parentOf(page)];
 if(!section||menu||off||wake())return;
 page=section.views[i];until=0;moonNext=false;
 if(page===4)receipt();
 notify('Demo only · No connected devices.');update()
}
$('overview').onclick=()=>selectView(0);
$('detail').onclick=()=>selectView(1);
function turn(d){
 if(off||wake())return;
 if(!menu&&!lock){
  const pos=roots.indexOf(parentOf(page));
  return move(roots[wrap(pos+d,roots.length)],d)
 }
 angle+=d*24;
 if(menu){
  if(!edit)row=wrap(row+d,6);
  else if(row===0)prefs[0]=limit(prefs[0]+d*5,5,100);
  else if(row<3)prefs[row]=limit(prefs[row]+d,0,30);
  else prefs[row]=+(d>0)
 }else if(page===5&&connected)volume=limit(volume+2*d,0,100);
 else if(page===8)row=wrap(row+d,4);
 else if(page===9){
  if(edit){let a=lamps[row];a.on=true;a.level=limit(a.level+5*d,1,100)}
  else{cancel();row=wrap(row+d,lamps.length)}
 }
 update()
}
function doublePress(){
 cancel();if(wake()||!lock||(page===5&&!connected))return;
 if(page===5){track=(track+1)%tracks.length;playing=true;notify('Playing “'+tracks[track][0]+'”.')}
 if(page===9){if(!online(row))msg('Light offline');else if(lamps[row].level<0)msg('Switch only');else edit=true}
 update()
}
function press(){
 if(wake())return;
 if(menu){if(row===5)return openMenu();edit=!edit}
 else if(!lock){
  const root=parentOf(page);
  return sections[root]?selectView(root===page?1:0):move(0)
 }
 else if(page===8){
  const before=weekScore();weekly[plannerIndex()]^=1<<row;savePrefs();
  const delta=weekScore()-before;
  notify((delta>0?'+':'')+delta+' XP · '+habits[row]+(Math.abs(delta)>points[row]?' with daily bonus':'')+'.')
 }else if(connected||page===9){
  if(page===9&&!online(row)){msg('Light offline');update();return}
  if(edit){edit=false;update();return}
  if(wait!==null)return doublePress();
  wait=setTimeout(()=>{
   wait=null;
   if(page===5){playing=!playing;notify(playing?'Playback resumed.':'Paused.')}
   else if(page===9){let a=lamps[row];a.on=!a.on;notify(a.name+(a.on?' on.':' off.'))}
   update()
  },320)
 }
 update()
}
function action(){
 if(wake())return;
 if(menu)return openMenu();
 if(page===5&&!connected&&!lock){msg('Connect the PC companion');update();return}
 if([5,8,9].includes(page)){const enter=!lock;reset();lock=enter;notify(lock?'Knob locked to '+titles[page]+'.':'Knob unlocked.')}
 else if(page===6)moonNext=!moonNext;
 else if(page===7)msg(job==='Offline'?'Q2 unavailable':'Sample status refreshed');
 else if(page===3)honk=performance.now()+1250;
 else if(page===1){if(loaded)next=!next;else msg('Next week not posted')}
 else if(page===4){
  if(printing)return;const sendingNext=next;printing=performance.now();notify('Sending both strips to the simulated X6…');$('mail').disabled=true;
  setTimeout(()=>{printing=0;$('mail').disabled=false;if(!off&&page===4&&!menu&&sendingNext===next){notify('Preview ready. No paper used.');$('slip').showModal();$('ticket').animate([{clipPath:'inset(0 0 100% 0)'},{clipPath:'inset(0)'}],{duration:650})}},2200)
 }else{msg('Refreshing…');setTimeout(()=>{if(!off&&!menu&&(page===0||page===2))msg('Sample data refreshed')},650)}
 update()
}
roots.forEach(i=>{
 const b=document.createElement('button');
 b.textContent=pages[i];
 b.onclick=()=>{if(!menu&&!off&&page!==i&&parentOf(page)===i)selectView(0);else move(i)};
 $('nav').append(b)
});
$('mail').onclick=()=>{wake();loaded=!loaded;move(1);next=loaded;receipt();$('mail').textContent=loaded?'Remove sample email':'Load next week’s email';notify(loaded?'Parsed seven days. Now viewing next week.':'Only this week is posted.');update()};
$('go').onclick=action;$('power').onclick=sleep;$('settings').onclick=openMenu;
$('turnLeft').onclick=()=>turn(-1);$('turnRight').onclick=()=>turn(1);$('press').onclick=press;$('dual').onclick=doublePress;
$('link').onclick=()=>{if(page===5)cancel();connected=!connected;wake();notify(connected?'PC connected.':page===9?'PC offline. Local lights still work.':'PC offline.');update()};
$('network').onchange=()=>{wake();cancel();edit=false;network=$('network').value;notify('Sample signal readings only.');update()};
$('job').onchange=()=>{wake();job=$('job').value;progress=job==='Complete'?100:64;update()};
for(let id of ['roomTemp','roomRH','roomOnline']) $(id).oninput=()=>{wake();roomTemp=+$('roomTemp').value;roomRH=+$('roomRH').value;roomOnline=$('roomOnline').checked;update()};
for(let id of ['day','clock','sky'])$(id).oninput=()=>{
 wake();day=+$('day').value;if(id==='day')$('clock').value=({1:1023,2:465,4:1365,5:45,6:760})[day];
 minute=+$('clock').value;weather=$('sky').selectedIndex;temp=[68,60,56,54][weather]-(minute<480||minute>1120?12:0);update()};
function holdButton(el,tap,long){
 let timer,held;
 el.onpointerdown=e=>{el.setPointerCapture(e.pointerId);held=false;timer=setTimeout(()=>{held=true;long()},800)};
 el.onpointerup=()=>{clearTimeout(timer);if(!held)tap()};
 el.onpointercancel=()=>clearTimeout(timer);el.onclick=e=>{if(e.detail===0)tap()};el.oncontextmenu=e=>e.preventDefault()
}
holdButton($('key'),action,sleep);holdButton($('topKey'),sleep,openMenu);
for(let el of [$('dial'),screenEl]){
 let origin,drag;
 el.onpointerdown=e=>{el.setPointerCapture(e.pointerId);origin=e.clientX-(el===screenEl?0:e.clientY);drag=false};
 el.onpointermove=e=>{if(!el.hasPointerCapture(e.pointerId)||off)return;let x=e.clientX-(el===screenEl?0:e.clientY);if(Math.abs(x-origin)>(lock||menu?13:26)){turn(Math.sign(x-origin)*(el===screenEl?-1:1));origin=x;drag=true}};
 el.onpointerup=()=>{if(!drag&&el!==screenEl)press()};
 el.onwheel=e=>{e.preventDefault();if(e.deltaY)turn(Math.sign(e.deltaY))};
}
$('dial').onclick=e=>{if(e.detail===0)press()};
document.onkeydown=e=>{if($('slip').open||['SELECT','INPUT'].includes(e.target.tagName)||e.ctrlKey||e.altKey||e.metaKey)return;
 let fn={ArrowLeft:()=>turn(-1),ArrowRight:()=>turn(1),Enter:press,' ':action,s:sleep,m:openMenu}[e.key];if(fn){e.preventDefault();if(!e.repeat)fn()}};
receipt();update();setInterval(()=>{
 if(job==='Printing'){progress+=.005;if(progress>=100){job='Complete';$('job').value=job;progress=100}}
 if(off)return;
 let delta=performance.now()-idle;if(!menu&&!lock&&prefs[2]&&delta>=prefs[2]*60000&&!(prefs[3]&&page===3)&&page!==0){page=0;update()}
 if(prefs[1]&&delta>=prefs[1]*60000&&!dim){dim=true;update()}render()
},50);
