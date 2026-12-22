const $=id=>document.getElementById(id),screenEl=$('screen'),g=screenEl.getContext('2d'),paper=$('ticket'),p=paper.getContext('2d');
const pages=['Today','Week','Weather','Drive','Print'], hints=['Refresh the schedule and forecast','Switch between published weeks','Refresh the forecast','Honk with a speech bubble','Print the planner strips'];
const pad=v=>('0'+v).slice(-2), time=(m)=>((Math.floor(m/60)%12)||12)+':'+pad(m%60)+(m%1440>=720?' PM':' AM'),dur=m=>Math.floor(m/60)+'h '+pad(m%60)+'m';
const C=['#10182f','#f9eedb','#ffa15e','#81e6cd','#99adce','#293b58','#fdda69'];
function box(x,y,w,h,color){g.fillStyle=typeof color==='number'?C[color]:color;g.fillRect(Math.round(x),Math.round(y),w,h)}
function txt(s,x,y,size=15,color=1,align='left'){g.font='bold '+size+'px monospace';g.textAlign=align;g.textBaseline='top';g.fillStyle=C[color];g.fillText(s,x,y)}
function circle(x,y,r,col){for(let i=-r;i<=r;i++){let w=Math.floor(Math.sqrt(r*r-i*i));box(x-w,y+i,2*w+1,1,col)}}
let page=3,off=false,dim=false,angle=18,next=false,loaded=false,idle=performance.now(),toast='',until=0,honk=0,printing=0;
let minute=1023,day=1,weather=0,temp=68;
const current=['OFF','06:00pm-11:30pm','05:00pm-12:00am','OFF','05:30pm-01:30am','12:00pm-06:30pm','OFF'];
const future=['10:00am-04:30pm','OFF','04:00pm-10:30pm','05:30pm-01:00am','OFF','11:00am-05:30pm','OFF'];
function sample(rows,later){
 const base=later?'2026-12-28':'2026-12-21';
 const subject=later?'Schedule 12/28/26 - 01/03/27':'Schedule 12/21/26 - 12/27/26';
 const html=rows.map((v,i)=>'<tr><th>'+DAY_NAMES[i]+':<br>'+addDays(base,i).slice(5).replace('-','/')+'</th><td>'+v+'</td></tr>').join('')+(later?'':' Store Meeting on 12/23/26 at 8:45 AM');
 return parseScheduleEmail(subject,html);
}
const weekA=sample(current,false),weekB=sample(future,true);
const coords=truck.map(row=>{let runs=[];for(const m of row.matchAll(/([0-9a-v])\1*/g))runs.push([m.index,m[0].length,colors[parseInt(m[1],32)]]);return runs});
function drive(f){
 const dark=minute<400||minute>1085,gold=!dark&&(minute<480||minute>1000),rain=weather>=2;
 const sky=dark?['101431','181e48','222e61','394276','565885']:weather?['253453','394864','53657d','728798','a4b2bf']:gold?['342853','673b78','aa4f7f','ed7367','ffb361']:['16558b','267db7','399bd7','67bfe7','b4e1ea'];
 sky.forEach((c,i)=>{box(0,i*33,320,34,'#'+c);if(i)for(let j=0;j<320;j+=4)box(j,i*33-2,2,2,'#'+c)});
 if(dark&&!weather){for(let i=0;i<63;i++)box((i*43)%320,55+(i*i*19)%77,2,1,i%7===Math.floor(f/10)%7?4:1);circle(239,90,17,1);circle(247,85,15,'#222e61')}
 if(!weather&&!dark){let sx=Math.round(55+205*(minute-400)/685),sy=gold?106:88;circle(sx,sy,gold?30:20,6);circle(sx,sy-3,gold?27:18,1);if(gold)for(let j=0;j<4;j++)box(sx-30,sy+4+j*6,61,2,'#ef866e')}
 for(let i=0;i<(weather?8:dark?0:2);i++){let x=(i*173+150+440-f/3%440)%440-100,y=74+i*37%48,b=weather?'#404e69':gold?'#ae4e76':1;box(x,y,73,5,b);box(x+10,y-5,42,6,b);box(x+16,y-10,21,6,b)}
 for(let l=0;l<2;l++)for(let x=0;x<320;x+=2){let q=x+f*(l?.6:.18),h=Math.round((l?Math.min(33,15+20*Math.sin(q*.047)+7*Math.cos(q*.09)):31+13*Math.sin(q*.038)+8*Math.sin(q*.086)+4*Math.cos(q*.24))/2)*2;
 box(x,154+l*11-h,2,70,(dark||weather)?['#424b73','#252e50'][l]:gold?['#a44c6e','#66385a'][l]:['#928899','#ba6a51'][l])}
 box(0,165,320,75,dark||rain?5:gold?'#9e4953':'#db8857');
 for(let i=0;i<6;i++){let x=(i*137+54+803-f*2%803)%803-15,h=i%3+1,b=dark?0:gold?'#352340':'#22454b';box(x,178-h*17,h*3,17*h,b);box(x-4*h,178-h*13,h*2,h*6,b);box(x-3*h,178-h*9,4*h,2*h,b);box(x+5*h,178-h*11,2*h,h*7,b);box(x+2*h,178-h*6,h*4,2*h,b)}
 box(0,178,320,62,0);box(0,181,320,2,4);box(0,183,320,50,rain?'#445270':'#303653');for(let i=0;i<5;i++)box(i*96-f*6%96,220,54,4,6);
 let x=97+Math.round(14*Math.sin(f*.03)),y=165-(f%37<4?1:0);
 if(dark||rain)for(let k=0;k<100;k+=2)for(let b=0;b<9+k/4;b+=3)if((k+b)%5<2)box(x+124+k,y+21-k/15+b,2,1,6);
 coords.forEach((row,j)=>row.forEach(([a,w,c])=>box(x+a,y+j,w,1,c)));
 for(const xx of [x+25,x+99]){for(let k=0;k<5;k++)box(xx-1+3.6*Math.cos(f*.35+k*1.257),y+33+3.6*Math.sin(f*.35+k*1.257),2,2,0);box(xx-1,y+33,3,3,1)}
 if(rain)for(let j=0;j<88;j++){let xx=(j*53+320-f*3%320)%320,yy=53+(j*j*17+f*8)%190;box(xx,yy,1,3,4);box(xx-1,yy+3,1,3,4)}
 if(weather===3){for(let j=0;j<30;j++)box(249-j/2+(j>=14?6:0),84+j,3,1,6);box(242,98,8,2,6)}
 txt(time(minute),10,10,28);txt(DAY_NAMES[day]+'  DEC '+(21+day),12,45,14);txt(temp+'°F',310,12,23,1,'right');txt(['CLEAR','CLOUDY','RAIN','STORM'][weather],310,43,14,6,'right');
 if(performance.now()<honk){box(x+65,126,66,26,1);box(x+72,151,8,6,1);txt('HONK!',x+73,131,16,0)}
}
function receipt(){
 const w=loaded?weekB:weekA;
 p.fillStyle='white';p.fillRect(0,0,384,866);p.fillStyle='black';
 const label=(s,x,y,z=13)=>{p.font='bold '+z+'px Arial';p.fillText(s,x,y)};
 for(let k=0;k<3;k++){let yy=k*424;label(['PRINT 1   MON – WED','PRINT 2   THU – SUN',''][k],4,yy+14,15);for(let i=k<2?178:0;i<384;i+=10)p.fillRect(i,yy+9,6,2)}
 w.days.forEach((r,i)=>{let x=(i===6?2:i%3)*132,y=24+(i>=3?424:0)+(i===6?175:0),h=i<5?394:165;
 label(DAY_NAMES[i],x,y+14,16);label(r.d.slice(5).replace('-','/'),x+77,y+14);if(r.e>=1440)label('+1',x+46,y+14);
 for(let t=0;t<h;t+=7)p.fillRect(x+119,y+t,1,4);
 let at=m=>y+20+Math.round((h-22)*(m-360)/1260);
 p.strokeRect(x+40.5,y+20.5,29,h-23);
 for(let j=6;j<=27;j++){let b=j%3?5:10;p.fillRect(x+40-b,at(j*60),b,1);if(j%(h<200?6:3)===0)label((j%12||12)+(j%24<12?'A':'P'),x+1,at(j*60)+(j===27?0:6),11)}
 if(r.off)label('OFF',x+76,y+h/2);else{p.fillRect(x+40,at(r.s),30,at(r.e)-at(r.s));[r.s,r.e].forEach((m,k)=>label(time(m).replace(' ','').slice(0,-1),x+74,at(m)+(k?0:11),11))}
 for(let mt of w.meetings.filter(m=>m.d===r.d)){for(let j=40;j<70;j+=4)p.fillRect(x+j,at(mt.t),2,2);label('MTG',x+74,at(mt.t)-2,10);label(time(mt.t).replace(' ','').slice(0,-1),x+74,at(mt.t)+10,10)}
 });
 $('save').href=paper.toDataURL();
}
const shift=r=>!r?'PENDING':r.off?'OFF':time(r.s).replace(' ','').slice(0,-1)+'–'+time(r.e).replace(' ','').slice(0,-1)+(r.e>=1440?' +1':'');
function render(){
 const now=performance.now(),f=Math.floor(now/50),pd=minute<180?day-1:day,m=minute<180?minute+1440:minute;
 box(0,0,320,240,0);
 if(off)return;
 if(page===3)drive(f);
 else{
 txt(pages[page].toUpperCase(),12,10,18,2);txt(page===0?DAY_NAMES[day]+' DEC '+(21+day):time(minute),308,12,15,1,'right');box(12,36,296,2,5);
 if(page===0){
 let r=weekA.days[pd],wait=r?.s-m,left=r?.e-m;
 txt(time(minute),12,50,42);txt(temp+'°F',307,61,19,6,'right');
 box(12,110,296,14,5);if(r&&!r.off)box(12+(r.s-360)*296/1260,110,Math.round((r.e-r.s)*296/1260),14,2);box(12+Math.max(0,m-360)*296/1260,106,2,22,1);
 txt(!r?'Schedule pending':r.off?'Off today':wait>0?'Work in '+dur(wait):left>0?'Shift: '+dur(left)+' left':'Done for today',12,139,20,3);
 txt(shift(r),12,167,15);txt(wait>0?(wait>30?dur(wait-30)+' free':'Time to go'):pd===2?'Meeting 8:45 AM':'',308,167,13,6,'right');
 txt('Classes start in '+(29-day)+' days',12,210,13,4);
 }else if(page===1){
 let w=next?weekB:weekA;txt(next?'DEC 28 – JAN 3':'DEC 21 – 27',12,46,13,3);
 w.days.forEach((r,i)=>{let y=70+i*20;if(!next&&i===pd)box(6,y-3,308,19,5);txt(DAY_NAMES[i],12,y,13,2);txt(shift(r),47,y,12);box(185,y+1,121,11,0);if(!r.off)box(185+(r.s-360)/12,y+1,Math.round((r.e-r.s)/12),11,3)});
 txt(dur(w.days.reduce((s,r)=>s+(r.off?0:r.e-r.s),0))+' scheduled',12,216,14,6)
 }else if(page===2){
 txt(temp+'°F',12,50,36);txt(['Clear','Cloudy','Rain','Thunderstorm'][weather],12,93,18,3);txt('Tempe, AZ',306,55,15,1,'right');txt('7:20a / 5:25p',306,83,14,2,'right');
 for(let i=0;i<7;i++){let x=29+44*i;txt(DAY_NAMES[(day+i)%7],x,126,13,4,'center');circle(x,155,8,6);if(i===3||i===4||(!i&&weather))box(x-11,155,25,9,4);txt(''+[71,70,68,63,66,69,68][i],x,177,16,1,'center');txt(''+(46-i),x,197,12,4,'center');txt((!i&&weather>=2?90:[0,5,10,70,25,5,0][i])+'%',x,215,12,3,'center')}
 }else{
 txt(loaded?'NEXT WEEK   DEC 28 – JAN 3':'THIS WEEK   DEC 21 – 27',160,44,14,3,'center');for(let j=0;j<2;j++)g.drawImage(paper,0,j*424,384,424,16+j*151,67,137,132);
 txt(printing?'Printing '+Math.min(100,Math.floor((now-printing)/22))+'%':'Press K0 to print',160,212,15,6,'center')
 }}
 if(now<until){box(12,201,296,33,0);txt(toast,160,209,15,6,'center')}
}
function notify(s){$('notice').textContent=s}
function msg(s){toast=s;until=performance.now()+1500;notify(s)}
function update(){
 $('time').textContent=time(minute);$('dial').style.setProperty('--r',angle+'deg');
 document.body.classList.toggle('dark',off);$('power').textContent=off?'☀ Wake':'☾ Sleep';
 $('go').textContent=off||dim?'Wake screen':'K0 · '+['Refresh','Switch week','Refresh','Honk','Print strips'][page];
 $('hint').textContent=off?'Press either button to wake.':dim?'Touch any control to brighten.':hints[page];
 [...$('nav').children].forEach((e,i)=>{e.classList.toggle('active',i===page);e.setAttribute('aria-pressed',i===page)});
 screenEl.style.filter=dim?'brightness(.18)':'';render();
}
function wake(){let was=off||dim;idle=performance.now();off=dim=false;update();return was}
function sleep(){if(off)return wake();off=true;dim=false;until=0;update()}
function move(i){if(wake())return;angle+=((i-page+7)%5-2)*39;page=(i+5)%5;next=false;until=0;update();screenEl.animate([{opacity:.42,transform:'scale(.93)'},{opacity:1,transform:'scale(1)'}],{duration:190})}
function action(){
 if(wake())return;
 if(page===3)honk=performance.now()+1250;
 else if(page===1){if(loaded)next=!next;else msg('Next week not posted')}
 else if(page===4){
 if(printing)return;printing=performance.now();notify('Sending both strips to the simulated X6…');$('mail').disabled=true;
 setTimeout(()=>{printing=0;$('mail').disabled=false;notify('Preview ready. No paper used.');if(!off){$('slip').showModal();$('ticket').animate([{clipPath:'inset(0 0 100% 0)'},{clipPath:'inset(0)'}],{duration:650})}},2200)
 }else{msg('Refreshing…');setTimeout(()=>{if(!off)msg('Sample data refreshed')},650)}
 update()
}
pages.forEach((s,i)=>{let b=document.createElement('button');b.textContent=s;b.onclick=()=>move(i);$('nav').append(b)});
$('mail').onclick=()=>{wake();loaded=!loaded;receipt();move(1);next=loaded;$('mail').textContent=loaded?'Remove sample email':'Load next week’s email';notify(loaded?'Parsed seven days. Print now selects next week.':'Only this week is posted.');update()};
$('go').onclick=action;$('power').onclick=sleep;
for(let id of ['day','clock','sky'])$(id).oninput=()=>{
 if(off)wake();idle=performance.now();day=+$('day').value;if(id==='day')$('clock').value=({1:1023,2:465,4:1365,5:45,6:760})[day];
 minute=+$('clock').value;weather=$('sky').selectedIndex;temp=[68,60,56,54][weather]-(minute<480||minute>1120?12:0);update()};
let hold,held=false;
$('key').onpointerdown=e=>{e.currentTarget.setPointerCapture(e.pointerId);held=false;hold=setTimeout(()=>{held=true;sleep()},800)};
$('key').onpointerup=()=>{clearTimeout(hold);if(!held)action()};$('key').onpointercancel=()=>clearTimeout(hold);$('key').onclick=e=>{if(e.detail===0)action()};$('key').oncontextmenu=e=>e.preventDefault();
for(let el of [$('dial'),screenEl]){
 let origin,drag;
 el.onpointerdown=e=>{el.setPointerCapture(e.pointerId);origin=e.clientX-(el===screenEl?0:e.clientY);drag=false};
 el.onpointermove=e=>{if(!el.hasPointerCapture(e.pointerId)||off)return;let x=e.clientX-(el===screenEl?0:e.clientY);if(Math.abs(x-origin)>26){move(page+Math.sign(x-origin)*(el===screenEl?-1:1));origin=x;drag=true}};
 el.onpointerup=()=>{if(!drag&&el!==screenEl)move(0)};
 el.onwheel=e=>{e.preventDefault();if(!off)move(page+Math.sign(e.deltaY))};
}
$('dial').onclick=e=>{if(e.detail===0)move(0)};
document.onkeydown=e=>{if($('slip').open||['SELECT','INPUT'].includes(e.target.tagName))return;
 let fn={ArrowLeft:()=>move(page-1),ArrowRight:()=>move(page+1),Enter:()=>move(0),' ':action,s:sleep}[e.key];if(fn){e.preventDefault();if(!e.repeat)fn()}};
receipt();update();setInterval(()=>{if(off)return;
 let delta=performance.now()-idle;if(delta>60000&&page!==3&&page!==0){page=0;update()}if(delta>300000&&!dim){dim=true;update()}render()},50);
