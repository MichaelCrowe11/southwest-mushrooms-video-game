/* Independent free-movement story adventure; original Spore Run art. */
const SporeAdventure=(()=>{
 const clamp=(v,a,b)=>Math.max(a,Math.min(b,v)),dist=(a,b)=>Math.hypot(a.x-b.x,a.y-b.y),exit={x:.5,y:.15};
 const missions=[
 {hero:'runner',bg:'valley',title:'Break the siege',hint:'Attack the guards, rescue the sprouts, and escape. Dash away from red attack rings.',kind:'rescue'},
 {hero:'luna',bg:'valley',title:'Hold the nursery',hint:'Protect the nursery from three waves. Luna has a longer attack range.',kind:'defend'},
 {hero:'runner',bg:'night',title:'Escape with Luna',hint:'Find Luna. Attack the pursuing shadows and keep close as you escort her.',kind:'escort'},
 {hero:'crown',bg:'cave',title:'The corrupted guardians',hint:'Defeat all three guardians. The Sun King deals heavy damage.',kind:'hunt'},
 {hero:'crown',bg:'storm',title:'Eye of the storm',hint:'Dash out of red rings. Attack during the gold opening. The storm grows faster at half health.',kind:'boss'}
 ];
 const spawn=(x,y,hp=2)=>({x,y,hp,maxHP:hp,wind:0,recover:0,stun:0});
 const core={x:.5,y:.43};
 function create(i){
  const m=missions[i],positions=[[.18,.34],[.80,.34],[.62,.64]];
  return {i,m,x:.5,y:.76,target:null,hp:5,age:0,inv:0,cool:0,attack:0,dash:0,dashTime:0,face:{x:0,y:-1},score:0,step:0,aspect:1,
   nodes:m.kind==='rescue'?positions.map(([x,y],n)=>({x,y,n,done:false})):[],
   companion:m.kind==='escort'?{x:.18,y:.34,joined:false}:null,
   boss:m.kind==='boss'?{x:.5,y:.39,hp:6,cycle:0,hit:false,impact:false}:null,
   enemies:m.kind==='rescue'?positions.map(([x,y])=>spawn(x,y,2)):m.kind==='escort'?[spawn(.28,.52),spawn(.75,.50),spawn(.72,.26)]:m.kind==='hunt'?[spawn(.22,.35,4),spawn(.78,.34,4),spawn(.50,.58,4)]:[],
   wave:0,spawnDelay:.4,coreHP:5,notice:m.hint,won:false,lost:false};
 }
 function ready(s){return s.boss?s.boss.hp===0:s.companion?s.companion.joined&&dist(s.companion,exit)<.13:s.m.kind==='defend'?s.wave===3&&s.enemies.every(e=>!e.hp):s.m.kind==='hunt'?s.enemies.every(e=>!e.hp):s.nodes.every(n=>n.done)}
 function damage(s){if(s.inv>0||s.lost)return;s.hp=Math.max(0,s.hp-1);s.inv=1.15;s.notice='Dodge!';if(!s.hp)s.lost=true}
 function act(s){
  if(s.won||s.lost||s.cool>0)return false;s.cool=.20;
  if(s.companion&&!s.companion.joined&&dist(s,s.companion)<.16){s.companion.joined=true;s.score+=200;s.notice='Luna: Stay close. We can make it together.';return true}
  const n=s.nodes.find(n=>!n.done&&dist(s,n)<.13);
  if(n){if(s.enemies[n.n]?.hp>0){s.notice='Defeat the guard first!';return false}n.done=true;s.score+=300;s.notice=ready(s)?'Everyone is free. Escape!':'Sprout saved!';return true}
  if(ready(s)&&dist(s,exit)<.14){s.won=true;s.score+=s.hp*100;return true}
  s.notice=ready(s)?'Reach the glowing exit.':'Use ATTACK against enemies. Interact rescues allies.';return false
 }
 function strike(s){
  if(s.won||s.lost||s.attack>0)return false;
  s.attack=s.m.hero==='crown'?.38:.24;
  const range=s.m.hero==='luna'?.24:.16, power=s.m.hero==='crown'?2:1;
  const b=s.boss;
  if(b&&b.hp>0){
   const open=b.hp>3?2.05:1.35;
   if(b.cycle>=open&&b.cycle<(b.hp>3?3.45:2.45)&&!b.hit&&dist(s,b)<.27){b.hp--;b.hit=true;s.score+=500;s.notice=b.hp===3?'Phase two! The storm is accelerating.':b.hp?'Direct hit!':'Storm defeated. Reach the exit.';return true}
   s.notice='Dodge red, strike gold.';return false
  }
  let hit=false;for(const e of s.enemies){if(e.hp>0&&dist(s,e)<range){e.hp=Math.max(0,e.hp-power);e.stun=.32;e.wind=0;e.recover=.7;hit=true;if(!e.hp)s.score+=250}}
  if(hit)s.notice='Spore strike!';return hit
 }
 function evade(s){
  if(s.won||s.lost||s.dash>0)return false;s.dash=s.m.hero==='runner'?.75:1.1;s.dashTime=.17;s.inv=Math.max(s.inv,.32);s.target=null;return true
 }
 function update(s,dt,input={x:0,y:0}){
  if(s.won||s.lost)return;dt=clamp(dt,0,.08);s.age+=dt;for(const k of ['cool','inv','attack','dash','dashTime'])s[k]=Math.max(0,s[k]-dt);
  let dx=input.x||0,dy=input.y||0;
  if(dx||dy)s.target=null;else if(s.target){dx=(s.target.x-s.x)*s.aspect;dy=s.target.y-s.y;if(Math.hypot(dx,dy)<.015){s.target=null;dx=dy=0}}
  const l=Math.hypot(dx,dy);
  if(l>.03){s.face={x:dx/l,y:dy/l}}
  if(s.dashTime>0){dx=s.face.x;dy=s.face.y}
  const m=Math.hypot(dx,dy),speed=(s.dashTime>0?1.65:s.m.hero==='runner'?.56:.47);
  if(m>.03){const scale=Math.min(1,m)/m*speed*dt;s.x=clamp(s.x+dx*scale/Math.max(1,s.aspect),.06,.94);s.y=clamp(s.y+dy*scale,.12,.82)}
  if(s.m.kind==='defend'&&s.enemies.every(e=>!e.hp)&&s.wave<3){s.spawnDelay-=dt;if(s.spawnDelay<=0){s.wave++;s.enemies=Array.from({length:s.wave+1},(_,n)=>spawn(n%2?.90:.10,.22+Math.floor(n/2)*.32,2));s.spawnDelay=1;s.notice='Wave '+s.wave+' of 3. Protect the nursery!'}}
  for(const e of s.enemies){
   if(!e.hp)continue;e.stun=Math.max(0,e.stun-dt);e.recover=Math.max(0,e.recover-dt);if(e.stun)continue;
   const target=s.m.kind==='defend'&&dist(e,s)>.19?core:s;const d=dist(e,target);
   if(e.wind>0){e.wind-=dt;if(e.wind<=0){if(dist(e,s)<.105)damage(s);else if(s.m.kind==='defend'&&dist(e,core)<.105){s.coreHP--;s.notice='The nursery is under attack!';if(s.coreHP<=0)s.lost=true}e.recover=1.05}continue}
   if(d<.085&&e.recover===0)e.wind=.43;
   else if(d>.065){e.x+=(target.x-e.x)/d*.12*dt;e.y+=(target.y-e.y)/d*.12*dt}
  }
  if(s.companion?.joined){const c=s.companion,d=dist(c,s);if(d>.065&&d<.5){c.x+=(s.x-c.x)/d*.46*dt;c.y+=(s.y-c.y)/d*.46*dt}}
  const b=s.boss;if(b?.hp>0){const old=b.cycle,fast=b.hp<=3,period=fast?2.65:3.7,impact=fast?1.05:1.55;b.cycle=(b.cycle+dt)%period;
   if(b.cycle<old){b.hit=false;b.impact=false;b.mark={x:s.x,y:s.y}}if(!b.mark)b.mark={x:s.x,y:s.y};
   if(b.cycle>=impact&&!b.impact){b.impact=true;if(dist(s,b.mark)<(fast?.22:.17))damage(s)}
  }
  if(ready(s)&&dist(s,exit)<.10){s.score+=s.hp*100;s.won=true}
 }
 function objective(s){return s.boss?'Dust Devil · '+s.boss.hp+'/6':s.companion?s.companion.joined?'Escort Luna':'Find Luna':s.m.kind==='defend'?'Wave '+s.wave+'/3 · Nursery '+s.coreHP+'/5':s.m.kind==='hunt'?'Guardians '+s.enemies.filter(e=>!e.hp).length+'/3':s.nodes.filter(n=>n.done).length+'/'+s.nodes.length+' rescued'}
 const cache={};function load(key){return cache[key]??=new Promise((ok,no)=>{const img=new Image();img.onload=()=>ok(img);img.onerror=()=>{delete cache[key];no(Error(key))};img.src=key+'.webp'})}
 async function assets(s){let keys=[...new Set([s.m.bg,s.m.hero,'luna','0','1','2','9','16','boss'])];return Object.fromEntries(await Promise.all(keys.map(async k=>[k,await load(k)])))}
 function draw(c,s,a,w,h){
  const x=v=>v*w,y=v=>v*h,u=Math.min(w,h),bg=a[s.m.bg],scale=Math.max(w/bg.width,h/bg.height);
  c.drawImage(bg,(w-bg.width*scale)/2,(h-bg.height*scale)/2,bg.width*scale,bg.height*scale);c.fillStyle='#06151fbc';c.fillRect(0,0,w,h);
  const ground=c.createRadialGradient(w*.5,h*.45,u*.06,w*.5,h*.45,u*.85);ground.addColorStop(0,'#48716b88');ground.addColorStop(1,'#081b24ef');c.fillStyle=ground;c.fillRect(0,h*.08,w,h*.8);
  function ring(p,r,col){c.strokeStyle=col;c.lineWidth=Math.max(2,u*.006);c.beginPath();c.ellipse(x(p.x),y(p.y),r*w,r*h*.65,0,0,Math.PI*2);c.stroke()}
  function halo(p,r,col){const g=c.createRadialGradient(x(p.x),y(p.y),0,x(p.x),y(p.y),r*u);g.addColorStop(0,col);g.addColorStop(1,'#00000000');c.fillStyle=g;c.fillRect(x(p.x)-r*u,y(p.y)-r*u,2*r*u,2*r*u)}
  function sprite(key,p,size,animated=false,alpha=1){
   const im=a[key],sz=u*size;c.save();c.globalAlpha=alpha;c.fillStyle='#0007';c.beginPath();c.ellipse(x(p.x),y(p.y)+sz*.25,sz*.36,sz*.12,0,0,Math.PI*2);c.fill();
   if(animated){const f=Math.floor(s.age*14)%24;c.drawImage(im,(f%8)*320,Math.floor(f/8)*320,320,320,x(p.x)-sz*.5,y(p.y)-sz*.65,sz,sz)}
   else c.drawImage(im,x(p.x)-sz*.5,y(p.y)-sz*.65,sz,sz);c.restore()
  }
  function label(p,t,col='#fff3d2'){c.fillStyle=col;c.textAlign='center';c.font='700 '+Math.max(12,u*.028)+'px system-ui';c.fillText(t,x(p.x),y(p.y)+u*.10)}
  for(let j=0;j<28;j++)halo({x:.04+.92*((j*.618)%1),y:.13+.65*((j*.414+s.age*.009)%1)},.025,'#e8ffb83b');
  const open=ready(s);halo(exit,.15,open?'#87ffb8cc':'#8294a344');ring(exit,.055,open?'#c8ffbb':'#64747d');label(exit,open?'EXIT':'SEALED');
  for(const n of s.nodes){const col=n.done?'#67ffac':s.m.order?['#6fd8ff','#ff9ccf','#ffdc72'][n.n]:'#ffce79';halo(n,.12,col+'88');ring(n,.05,col);sprite(s.m.order?['0','2','9'][n.n]:'1',n,.15);label(n,n.done?'Complete':s.m.order?['Blue','Pink','Gold'][n.n]:'Rescue',col)}
  if(s.m.kind==='defend'){halo(core,.16,'#7cffa8aa');sprite('9',core,.23);label(core,'NURSERY '+s.coreHP+'/5')}
  for(const e of s.enemies){if(!e.hp)continue;halo(e,.09,'#da5bff66');if(e.wind>0)ring(e,.105,'#ff5149');sprite('16',e,e.maxHP>2?.20:.14,false,e.stun?.35:1);label(e,'♥'.repeat(e.hp),'#ffb3a5')}
  if(s.companion){sprite('luna',s.companion,.21,true);label(s.companion,'Luna')}
  if(s.boss?.hp>0){const b=s.boss;if(!b.impact&&b.mark){halo(b.mark,.23,'#ff503c77');ring(b.mark,.18,'#ff5e43')}const gold=b.cycle>=(b.hp>3?2.05:1.35)&&b.cycle<(b.hp>3?3.45:2.45)&&!b.hit;halo(b,.27,gold?'#ffd360aa':'#bd4a9e77');sprite('boss',b,.39);label(b,gold?'STRIKE NOW':'DODGE')}
  if(s.target)ring(s.target,.025,'#ffffff88');sprite(s.m.hero,s,.22,true,s.inv>0&&Math.floor(s.age*14)%2?.45:1);if(s.attack>0)ring(s,s.m.hero==='luna'?.23:.15,'#9dfaff');if(s.dashTime>0)halo(s,.13,'#b0f9ff88')
 }
 let current=null,raf=0,token=0,keys=new Set(),paused=false,art=null,cb=null,last=0,joy={id:null,x:0,y:0};
 const $=id=>document.getElementById(id);function clear(){keys.clear();joy={id:null,x:0,y:0};const knob=$('joyKnob');if(knob)knob.style.transform='translate(-50%,-50%)'}
 function stop(){token++;cancelAnimationFrame(raf);clear();current=null;art=null;paused=false;$('adventure').hidden=true}
 function hud(){$('adventureObjective').textContent=objective(current);$('adventureHearts').textContent='♥'.repeat(current.hp)+'♡'.repeat(5-current.hp);$('adventureNote').textContent=current.notice;const dash=$('adventureDash');if(dash)dash.textContent=current.dash>0?current.dash.toFixed(1)+'s':'DODGE'}
 function resize(){const c=$('adventureCanvas'),d=Math.min(devicePixelRatio||1,2);c.width=Math.max(1,Math.round(c.clientWidth*d));c.height=Math.max(1,Math.round(c.clientHeight*d));if(current)current.aspect=c.width/c.height}
 function frame(now){if(!current||paused||!art)return;let x=joy.x,y=joy.y;for(const v of keys){if(v==='left')x--;if(v==='right')x++;if(v==='up')y--;if(v==='down')y++}
  update(current,Math.min(.05,Math.max(0,(now-last)/1000)),{x,y});last=now;cb.tick?.(current.i);hud();const c=$('adventureCanvas');draw(c.getContext('2d'),current,art,c.width,c.height);
  if(current.won||current.lost){paused=true;clear();cb.finish(current);return}raf=requestAnimationFrame(frame)
 }
 async function start(i,callbacks){stop();const mine=token;cb=callbacks;current=create(i);$('adventure').hidden=false;$('adventureTitle').textContent=current.m.title;hud();resize();
  try{const a=await assets(current);if(mine!==token)return;art=a;last=performance.now();raf=requestAnimationFrame(frame)}catch(e){if(mine===token){stop();cb.error(e)}}
 }
 function pause(){paused=true;clear();cancelAnimationFrame(raf)}
 function resume(){if(!current)return;paused=false;last=performance.now();cancelAnimationFrame(raf);if(art)raf=requestAnimationFrame(frame)}
 function activate(kind='interact'){if(current&&!paused){const ok=kind==='attack'?strike(current):kind==='dash'?evade(current):act(current);cb.feedback?.(ok,kind);hud()}}
 function bind(){
  const pad=$('adventureJoystick'),knob=$('joyKnob');
  function move(e){const r=pad.getBoundingClientRect(),dx=(e.clientX-r.left-r.width/2)/(r.width*.34),dy=(e.clientY-r.top-r.height/2)/(r.height*.34),l=Math.max(1,Math.hypot(dx,dy));joy.x=Math.abs(dx/l)<.06?0:dx/l;joy.y=Math.abs(dy/l)<.06?0:dy/l;knob.style.transform='translate(calc(-50% + '+(joy.x*r.width*.28)+'px),calc(-50% + '+(joy.y*r.height*.28)+'px))'}
  pad.addEventListener('pointerdown',e=>{if(!current||paused||joy.id!==null)return;e.preventDefault();joy.id=e.pointerId;pad.setPointerCapture(e.pointerId);move(e)});
  pad.addEventListener('pointermove',e=>{if(joy.id===e.pointerId)move(e)});
  for(const ev of ['pointerup','pointercancel','lostpointercapture'])pad.addEventListener(ev,e=>{if(joy.id===e.pointerId){joy={id:null,x:0,y:0};knob.style.transform='translate(-50%,-50%)'}});
  $('adventureCanvas').addEventListener('pointerdown',e=>{if(!current||paused||joy.id!==null)return;const r=e.currentTarget.getBoundingClientRect();current.target={x:clamp((e.clientX-r.left)/r.width,.06,.94),y:clamp((e.clientY-r.top)/r.height,.12,.82)}});
  const ctrl=$('adventureControls');
  ctrl.addEventListener('pointerdown',e=>{const b=e.target.closest('[data-dir]');if(!b||!current||paused)return;e.preventDefault();activate(b.dataset.dir)});
  ctrl.addEventListener('click',e=>{const b=e.target.closest('[data-dir]');if(e.detail===0&&b&&current&&!paused)activate(b.dataset.dir)});
  const key={arrowleft:'left',a:'left',arrowright:'right',d:'right',arrowup:'up',w:'up',arrowdown:'down',s:'down'};
  window.addEventListener('keydown',e=>{if(!current||paused)return;const k=e.key.toLowerCase();if(key[k]){e.preventDefault();keys.add(key[k])}else if([' ','e','shift'].includes(k)&&!e.repeat){e.preventDefault();activate(k===' '?'attack':k==='shift'?'dash':'interact')}});
  window.addEventListener('keyup',e=>keys.delete(key[e.key.toLowerCase()]));window.addEventListener('blur',clear);window.addEventListener('resize',()=>{if(current)resize()})
 }
 return {missions,create,update,act,strike,evade,ready,objective,start,stop,pause,resume,bind,snapshot:()=>current&&({i:current.i,x:current.x,y:current.y,kind:current.m.kind,hp:current.hp,loaded:!!art,objective:objective(current)})};
})();