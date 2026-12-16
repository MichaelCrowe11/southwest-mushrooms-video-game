/* Independent free-movement story adventure; original Spore Run art. */
const SporeAdventure=(()=>{
 const clamp=(v,a,b)=>Math.max(a,Math.min(b,v)),dist=(a,b)=>Math.hypot(a.x-b.x,a.y-b.y),exit={x:.5,y:.15};
 const missions=[
 {hero:'runner',bg:'valley',title:'Rescue the sprouts',hint:'Approach each sprout and press ACT. Rescue all three, then reach the exit.',kind:'rescue'},
 {hero:'luna',bg:'valley',title:'Awaken the nursery',hint:'Activate the relays in order: Blue, Pink, Gold.',kind:'relay',order:[0,1,2]},
 {hero:'runner',bg:'night',title:'Escort Luna',hint:'Approach Luna and press ACT. Lead her to the exit, staying close.',kind:'escort'},
 {hero:'crown',bg:'cave',title:'Rekindle the heart',hint:'The inscription reads Gold, Blue, Pink. Activate the relays in that order.',kind:'relay',order:[2,0,1]},
 {hero:'crown',bg:'storm',title:'Defeat the Dust Devil',hint:'Dodge the red warning ring. Move near the boss and press ACT when it glows gold.',kind:'boss'}
 ];
 function create(i){
  const m=missions[i];return {i,m,x:.5,y:.78,target:null,hp:3,age:0,inv:0,cool:0,score:0,step:0,
   nodes:(m.kind==='escort'||m.kind==='boss'?[]:[[.18,.34],[.80,.34],[.62,.64]]).map(([x,y],n)=>({x,y,n,done:false})),
   companion:m.kind==='escort'?{x:.18,y:.34,joined:false}:null,
   boss:m.kind==='boss'?{x:.5,y:.39,hp:4,cycle:0,hit:false,impact:false}:null,
   enemies:['rescue','escort'].includes(m.kind)?[{x:.28,y:.52,phase:0},{x:.75,y:.50,phase:2}]:[],
   notice:m.hint,won:false,lost:false};
 }
 function ready(s){return s.boss?s.boss.hp===0:s.companion?s.companion.joined&&dist(s.companion,exit)<.13:s.nodes.every(n=>n.done)}
 function damage(s){if(s.inv>0||s.lost)return;s.hp--;s.inv=1.5;s.notice='Watch out!';if(!s.hp)s.lost=true}
 function act(s){
  if(s.won||s.lost||s.cool>0)return false;s.cool=.35;
  const b=s.boss;
  if(b){if(b.hp>0&&b.cycle>=2.2&&b.cycle<3.5&&!b.hit&&dist(s,b)<.25){b.hp--;b.hit=true;s.score+=500;s.notice=b.hp?'Direct hit! Dodge the next storm.':'The storm is broken. Reach the exit.';return true}
   s.notice='Strike close to the boss during the gold opening.';return false}
  if(s.companion&&!s.companion.joined&&dist(s,s.companion)<.15){s.companion.joined=true;s.score+=200;s.notice='Luna: Lead me to safety.';return true}
  const n=s.nodes.find(n=>!n.done&&dist(s,n)<.13);
  if(n){if(s.m.order&&n.n!==s.m.order[s.step]){s.nodes.forEach(v=>v.done=false);s.step=0;s.notice='Sequence reset. '+s.m.hint;return false}
   n.done=true;s.step++;s.score+=200;s.notice=ready(s)?'Path open. Reach the exit.':'Objective complete!';return true}
  const near=s.enemies.filter(e=>dist(s,e)<.23);if(near.length){near.forEach(e=>e.stun=2.5);s.notice='Spore pulse! Shadows repelled.';return true}
  s.notice='Move closer to a glowing objective or shadow.';return false
 }
 function update(s,dt,input={x:0,y:0}){
  if(s.won||s.lost)return;dt=clamp(dt,0,.05);s.age+=dt;s.cool=Math.max(0,s.cool-dt);s.inv=Math.max(0,s.inv-dt);
  let dx=input.x||0,dy=input.y||0;
  if(dx||dy)s.target=null;else if(s.target){dx=s.target.x-s.x;dy=s.target.y-s.y;if(Math.hypot(dx,dy)<.015){s.target=null;dx=dy=0}}
  const l=Math.hypot(dx,dy);if(l){s.x=clamp(s.x+dx/l*.32*dt,.06,.94);s.y=clamp(s.y+dy/l*.32*dt,.12,.82)}
  for(const e of s.enemies){e.stun=Math.max(0,(e.stun||0)-dt);if(e.stun)continue;e.x=clamp(e.x+Math.cos(s.age*1.5+e.phase)*.07*dt,.12,.88);e.y=clamp(e.y+Math.sin(s.age*1.8+e.phase)*.07*dt,.2,.75);if(dist(s,e)<.07)damage(s)}
  if(s.companion?.joined){const c=s.companion,d=dist(c,s);if(d>.065&&d<.35){c.x+=(s.x-c.x)/d*.27*dt;c.y+=(s.y-c.y)/d*.27*dt}}
  const b=s.boss;if(b?.hp>0){const old=b.cycle;b.cycle=(b.cycle+dt)%3.8;if(b.cycle<old){b.hit=false;b.impact=false;b.mark={x:s.x,y:s.y}}if(!b.mark)b.mark={x:s.x,y:s.y};if(b.cycle>=1.6&&b.cycle<2.2&&!b.impact){b.impact=true;if(dist(s,b.mark)<.18)damage(s)}}
  if(ready(s)&&dist(s,exit)<.10){s.score+=s.hp*100;s.won=true}
 }
 function objective(s){return s.boss?'Dust Devil: '+s.boss.hp+'/4 health':s.companion?s.companion.joined?'Escort Luna':'Find Luna':s.nodes.filter(n=>n.done).length+'/'+s.nodes.length+(s.m.order?' relays':' sprouts')}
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
  for(const e of s.enemies){halo(e,.09,'#da5bff66');sprite('16',e,.14,false,e.stun?.35:1)}
  if(s.companion){sprite('luna',s.companion,.21,true);label(s.companion,'Luna')}
  if(s.boss?.hp>0){const b=s.boss;if(b.cycle<2.2&&b.mark){halo(b.mark,.23,'#ff503c77');ring(b.mark,.18,'#ff5e43')}const gold=b.cycle>=2.2&&b.cycle<3.5;halo(b,.27,gold?'#ffd360aa':'#bd4a9e77');sprite('boss',b,.39);label(b,gold?'STRIKE NOW':'DODGE')}
  if(s.target)ring(s.target,.025,'#ffffff88');sprite(s.m.hero,s,.22,true,s.inv>0&&Math.floor(s.age*14)%2?.45:1);if(s.cool>0)ring(s,.10,'#9dfaff')
 }
 let current=null,raf=0,token=0,held=new Map(),keys=new Set(),paused=false,art=null,cb=null,last=0;
 const $=id=>document.getElementById(id);function clear(){held.clear();keys.clear()}
 function stop(){token++;cancelAnimationFrame(raf);clear();current=null;art=null;paused=false;$('adventure').hidden=true}
 function hud(){$('adventureObjective').textContent=objective(current);$('adventureHearts').textContent='♥'.repeat(current.hp)+'♡'.repeat(3-current.hp);$('adventureNote').textContent=current.notice}
 function resize(){const c=$('adventureCanvas'),d=Math.min(devicePixelRatio||1,2);c.width=Math.max(1,Math.round(c.clientWidth*d));c.height=Math.max(1,Math.round(c.clientHeight*d))}
 function frame(now){if(!current||paused||!art)return;let x=0,y=0;for(const v of [...held.values(),...keys]){if(v==='left')x--;if(v==='right')x++;if(v==='up')y--;if(v==='down')y++}
  update(current,Math.min(.05,Math.max(0,(now-last)/1000)),{x,y});last=now;cb.tick?.(current.i);hud();const c=$('adventureCanvas');draw(c.getContext('2d'),current,art,c.width,c.height);
  if(current.won||current.lost){paused=true;clear();cb.finish(current);return}raf=requestAnimationFrame(frame)
 }
 async function start(i,callbacks){stop();const mine=token;cb=callbacks;current=create(i);$('adventure').hidden=false;$('adventureTitle').textContent=current.m.title;hud();resize();
  try{const a=await assets(current);if(mine!==token)return;art=a;last=performance.now();raf=requestAnimationFrame(frame)}catch(e){if(mine===token){stop();cb.error(e)}}
 }
 function pause(){paused=true;clear();cancelAnimationFrame(raf)}
 function resume(){if(!current)return;paused=false;last=performance.now();cancelAnimationFrame(raf);if(art)raf=requestAnimationFrame(frame)}
 function activate(){if(current&&!paused){cb.feedback?.(act(current));hud()}}
 function bind(){
  $('adventureCanvas').addEventListener('pointerdown',e=>{if(!current||paused)return;const r=e.currentTarget.getBoundingClientRect();current.target={x:clamp((e.clientX-r.left)/r.width,.06,.94),y:clamp((e.clientY-r.top)/r.height,.12,.82)}});
  const ctrl=$('adventureControls');
  ctrl.addEventListener('pointerdown',e=>{const b=e.target.closest('[data-dir]');if(!b||!current||paused)return;e.preventDefault();b.setPointerCapture(e.pointerId);if(b.dataset.dir==='act')activate();else held.set(e.pointerId,b.dataset.dir)});
  for(const ev of ['pointerup','pointercancel','lostpointercapture'])ctrl.addEventListener(ev,e=>held.delete(e.pointerId));
  ctrl.addEventListener('click',e=>{const b=e.target.closest('[data-dir]');if(e.detail!==0||!b||!current||paused)return;if(b.dataset.dir==='act')activate();else{const v={left:[-.08,0],right:[.08,0],up:[0,-.08],down:[0,.08]}[b.dataset.dir];current.target={x:clamp(current.x+v[0],.06,.94),y:clamp(current.y+v[1],.12,.82)}}});
  const key={ArrowLeft:'left',a:'left',ArrowRight:'right',d:'right',ArrowUp:'up',w:'up',ArrowDown:'down',s:'down'};
  window.addEventListener('keydown',e=>{if(!current||paused)return;if(key[e.key]){e.preventDefault();keys.add(key[e.key])}else if((e.key===' '||e.key==='e')&&!e.repeat){e.preventDefault();activate()}});
  window.addEventListener('keyup',e=>keys.delete(key[e.key]));window.addEventListener('blur',clear);window.addEventListener('resize',()=>{if(current)resize()})
 }
 return {missions,create,update,act,ready,objective,start,stop,pause,resume,bind,snapshot:()=>current&&({i:current.i,x:current.x,y:current.y,kind:current.m.kind,hp:current.hp,loaded:!!art,objective:objective(current)})};
})();