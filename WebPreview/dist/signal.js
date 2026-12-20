'use strict';
const $=id=>document.getElementById(id), canvas=$('land'), ctx=canvas.getContext('2d',{alpha:false});
const clamp=(v,a=0,b=1)=>Math.max(a,Math.min(b,v)),{sin,cos,PI,abs,round,floor}=Math;
const touch=()=>matchMedia('(pointer:coarse)').matches||innerWidth<700;
const sp=['Blue Oyster','Lion’s Mane','Pink Oyster','Gold Oyster','Storm gems'],names=['Sonoran Sunrise','The Grow Room','Moonlight Market','Glow Caverns','Dust Devil Gorge'],goals=[5,7,9,11,10];
const icons=[0,1,2,9,11],skins=['runner','luna','crown'],cost=[0,3,10],labels=['Shiitake','Luna','Sun King'];
const targetFile=i=>icons[i]+'.webp';
const haptic=style=>window.webkit?.messageHandlers?.impact?.postMessage(style);
const films=['watch?v=goiLWZfnyYI','watch?v=9BaXvKDDRGY','@SouthwestMushrooms'];
const film=i=>'<a target="_blank" rel="noopener" href="https://www.youtube.com/'+films[Math.min(i,2)]+'">'+['Watch the oyster harvest','Tour the grow room','Visit Southwest Mushrooms on YouTube'][Math.min(i,2)]+'</a>';
const fmt=n=>n.toLocaleString('en-US');
const svg=(id,cls='')=>'<svg class="'+cls+'"><use href="#'+id+'"/></svg>';
const button=(act,label,cls='gold')=>'<button class="'+cls+'" data-a="'+act+'">'+label+'</button>';
const badge=i=>'<img alt="'+sp[i]+'" src="'+targetFile(i)+'">';
let memory={stars:[0,0,0,0,0],skin:0,scores:[0,0,0],won:[false,false,false],best:0,mute:false};
try{Object.assign(memory,JSON.parse(localStorage.getItem('trial-run-1')))}catch{}
for(let i=0;i<5;i++){memory.scores[i]??=0;memory.won[i]??=false;if(memory.won[i])memory.stars[i]=Math.max(memory.stars[i],1)}
memory.bells??=[0,0,0,0,0];
const dispatch=[
 ['Pip’s last signal','Three days since Pip vanished. Now his tune is leading you to the dry well. Bring five blue caps to light the way.','Collect five Blue Oysters. Jump through all three blue bells for a shield in every guardian fight.'],
 ['A door in the dark','The grow room is sealed. Someone has stacked crates against the doors from inside.','Jump, then slam to break the barricades. Each smashed crate feeds your rush.'],
 ['Midnight exchange','The courier at the night market has Inés’s wrench. He wants nine Pink Oysters before he’ll talk.','Watch the shifting pink caps. They settle into a lane just before you arrive.'],
 ['The cave answers','You tap the wrench against a stone. Three taps answer from deep in the rock.','Red lanes collapse. Move sideways when you see the warning, even in midair.'],
 ['The eye of the storm','The Dust Devil has swallowed the signal. Every storm gem you catch fires back.','Dodge the marked lane. Land ten gem strikes to clear the gorge.']
];
const replies=['Three notes rise from the dry well. This time a voice follows. “Don’t start the pumps.”','Behind the crates, a receipt. Someone sold Inés’s wrench at the night market.','Inside the handle, a scrap of paper reads “Knock three times at the mouth of the cave.”','The tapping stops. A column of sand tears across the ridge, carrying the light with it.','The storm folds in on itself. Two enormous eyes open beneath the sand.'];
const starCount=()=>memory.stars.reduce((n,v)=>n+v,0);
function stars(n){return '<div class="stars" aria-label="'+n+' of 3 stars">'+[1,2,3].map(i=>svg('star',i>n?'dim':'')).join('')+'</div>'}
function save(){try{localStorage.setItem('trial-run-1',JSON.stringify(memory))}catch{}}
const imgs={},loaded=new Map();
const skies=['valley','valley','night','cave','storm'];
function loadArt(key){
 if(!loaded.has(key))loaded.set(key,new Promise((resolve,reject)=>{
  const i=imgs[key]=new Image();
  i.onload=resolve;i.onerror=()=>{loaded.delete(key);reject(new Error('Missing art '+key))};
  i.src=key+(key==='southwest-mushrooms'?'.png':'.webp')
 }));
 return loaded.get(key)
}
async function loadRoute(i){
 const needed=[skies[i],skins[memory.skin],'sand','southwest-mushrooms',...Array.from({length:18},(_,n)=>n)];
 if(i===4)needed.push('boss');
 await Promise.all(needed.map(loadArt));
 // Release full-resolution backgrounds and animation sheets from previous routes.
 for(const key of [...skins,...skies,'boss'])if(!needed.includes(key)){loaded.delete(key);delete imgs[key]}
}
for(let i=0;i<37;i++){
 const p=document.createElement('i'),r=Math.random()*5+1;
 p.style.cssText='left:'+Math.random()*97+'%;width:'+r+'px;height:'+r+'px;animation-duration:'+(7+Math.random()*13)+'s;animation-delay:-'+20*Math.random()+'s';$('pollen').append(p)
}
let audio,bus,beat=0,next=0;
function enableAudio(){
 if(!audio&&window.AudioContext)try{audio=new AudioContext();bus=audio.createGain();bus.connect(audio.destination)}catch{}
 if(audio){if(audio.state==='suspended')audio.resume().catch(()=>{});bus.gain.value=memory.mute?0:.48}
}
function tone(f,d=.15,type='sine',v=.12,delay=0,end=f){
 if(!audio||memory.mute||audio.state!=='running')return;
 const t=audio.currentTime+delay,o=audio.createOscillator(),g=audio.createGain();
 o.type=type;o.frequency.setValueAtTime(f,t);o.frequency.exponentialRampToValueAtTime(end,t+d*.8);
 g.gain.setValueAtTime(.0001,t);g.gain.linearRampToValueAtTime(v,t+.009);g.gain.exponentialRampToValueAtTime(.0001,t+d);
 o.connect(g);g.connect(bus);o.start(t);o.stop(t+d+.02)
}
const chime=(a,step=.089)=>a.forEach((f,i)=>tone(f,.32,'triangle',.27,i*step));
function music(){
 if(!audio||memory.mute||audio.state!=='running')return;
 next=Math.max(next,audio.currentTime);
 while(next<audio.currentTime+.14){
  const t=next-audio.currentTime,k=beat%16,bar=floor(beat/16)%8,r=[146.83,174.61,130.81,196,146.83,174.61,220,196][bar]*([1,1.125,.75,1.333,.667][G.i]);
  if(G.i===4&&k%4===3)tone(140,.13,'triangle',.21,t,51);
  if(G.i===3&&k%3===0)tone(r*4,.55,'sine',.066,t);
  if(k%4===0)tone(142,.16,'sine',.23,t,43);
  if(k%4===2)tone(2300,.055,'triangle',.026,t,880);
  if([0,3,6,8,11,14].includes(k))tone(r*(k===6||k===14?.75:.5),.34,'triangle',.185,t);
  if([2,6,10,14].includes(k)) [1,1.5,2].forEach(f=>tone(r*f,.18,'triangle',.044,t));
  const n=[0,7,12,-1,10,-1,7,5,7,-1,3,5,7,-1,12,-1][(k+4*(bar%2))%16];
  if(n>=0&&(bar%2||k%2===0||G.rush>0))tone(r*2*2**(n/12),.24,'sine',.074,t);
  beat++;next+=60/(G.rush>0?154:116+G.i*10)/4
 }
}
function soundUI(){
 $('sound').innerHTML=svg(memory.mute?'mute':'vol');$('sound').setAttribute('aria-label',memory.mute?'Turn sound on':'Mute sound')
}
soundUI();
document.addEventListener('fullscreenchange',()=>{$('expand').innerHTML=svg(document.fullscreenElement?'small':'full');$('expand').setAttribute('aria-label',document.fullscreenElement?'Exit full screen':'Full screen');resize()});
const full=!!document.fullscreenEnabled;
$('expand').hidden=!full;
let state='home',G,origin,focusReturn;
function panel(title,body,tag='',canClose=false){
 const box=$('box');if($('overlay').hidden)focusReturn=document.activeElement;
 $('overlay').hidden=false;syncTouch();box.innerHTML=(canClose?'<button class="close" data-a="close" aria-label="Close">'+svg('x')+'</button>':'')+(tag?'<div class="tag">'+tag+'</div>':'')+'<h2 id="heading">'+title+'</h2>'+body;
 box.scrollTop=0;box.querySelector('.gold,button:last-child')?.focus({preventScroll:true})
}
function hidePanel(){$('overlay').hidden=true;$('box').innerHTML='';syncTouch()}
function readSlot(key,otherwise){
 try{return JSON.parse(localStorage.getItem(key))??otherwise}catch{return otherwise}
}
const progress=()=>journey(memory,readSlot('trial-understory-chapter-01',{}),Number(readSlot('trial-rush-best',0)));
function refreshHome(){
 const j=progress();
 $('continueLabel').textContent=j.next<0?'Journey complete':j.started||memory.whistle?'Continue':'Play campaign';
 $('chapterName').textContent=!j.started&&!memory.whistle?'Prologue · The stolen whistle':(j.next<0?'8 / 8':('Chapter '+(j.next+1)))+' · '+j.name;
 $('progressDots').innerHTML=j.steps.map((s,i)=>'<i class="'+(s[2]?'done':j.next===i?'now':'')+'"></i>').join('');
}
function journal(){
 const j=progress();
 panel(j.next<0?'Basin restored':'Your journey','<p class="foot">'+(j.next<0?'Pip whistles from the ridge. This time, every light in the valley answers.':'Follow the gold marker.')+'</p>'+
 j.steps.map(([name,act,done],i)=>'<button class="leg '+(i===j.next?'next':'')+'" '+(i===2&&!j.steps[1][2]?'disabled style="opacity:.65"':'data-a="'+(i===1&&done?'library':act)+'"')+'><span>'+ (i+1)+' · '+name+'</span><b>'+(done?'✓':j.next===i?'NEXT':i===2&&!j.steps[1][2]?'After 2':'›')+'</b></button>').join('')+
 '<p class="foot">'+starCount()+'/15 stars · '+j.paths.length+'/2 endings · Boss best '+fmt(Number(readSlot('trial-rush-best',0)))+'</p>'+(j.steps[7][2]?button('encore','Replay Pip’s ending','plain'):'')+button('boss','Boss Rush','plain')+button('wild','Wild Hunt','plain')+button('orchard','Bell Orchard','plain')+button('hollow','Lantern Hollow','plain')+button('library','Story & films','plain')+button('close','Back'),j.total+' / 8 stages',true)
}
let frame3D=null,runner3D=null,rigEpoch=0,basinBootTimer=null,basinRetry=null;
const basinBootTimeoutMs=20000;
function clearBasinBoot(){clearTimeout(basinBootTimer);basinBootTimer=null}
function releaseRig(){
 rigEpoch++;
 if(runner3D){runner3D.dispose();runner3D=null}
}
function prepareRig(){
 if(runner3D||memory.skin!==0||!window.WebGL2RenderingContext)return;
 const token=++rigEpoch;
 import('./arcade-rig.js?v=17a').then(({avatar})=>{
   if(token===rigEpoch&&G&&!frame3D)runner3D=avatar()
 }).catch(()=>{}) // Sprite fallback for WebGL-disabled browsers
}
function leaveBasin(){
 if(!frame3D)return;
 clearBasinBoot();frame3D.remove();frame3D=null;$('screen').inert=false;$('travel').hidden=true;
 memory.mute=readSlot('trial-muted',memory.mute);soundUI();home();$('play').focus()
}
function enterBasin(kind){
 if(frame3D)return;
 home();state='basin';$('travelText').textContent=kind==='hollow'?'Entering Lantern Hollow…':'Entering the basin…';audio?.suspend().catch(()=>{});
 $('screen').inert=true;$('travel').hidden=false;
 const frame=document.createElement('iframe');frame3D=frame;
 frame.title='Spore Run · '+(kind==='boss'?'Boss Rush':kind==='hollow'?'Lantern Hollow':'Story');frame.allow='autoplay; fullscreen';
 frame.src=kind==='hollow'?'hollow.html?v=17a':'signal-basin.html?v=18#'+kind;frame.id='basin';frame.style.visibility='hidden';
 basinBootTimer=setTimeout(()=>{
  if(frame3D!==frame)return;
  leaveBasin();basinRetry=kind;
  panel('3D preview did not load','<p>Try loading this chapter again, or return to the main menu. Your saved progress is unchanged.</p>'+button('retryBasin','Retry 3D')+button('home','Main menu','plain'));
 },basinBootTimeoutMs);
 document.body.append(frame)
}
window.addEventListener('message',e=>{
 if(!frame3D||e.source!==frame3D.contentWindow||e.origin!==location.origin)return;
 if(e.data==='hollow'||e.data==='returnStory'){leaveBasin();enterBasin(e.data==='hollow'?'hollow':'fromHollow');return}
 if(e.data==='graphicsLost'){
  const retry=frame3D.src.includes('hollow.html')?'hollow':frame3D.src.split('#').pop();
  leaveBasin();
  panel('Graphics paused','<p>Your last checkpoint is saved on this browser.</p>'+button(retry,'Reload 3D')+button('home','Main menu','plain'));return
 }
 if(e.data==='whistle'){memory.whistle=true;save();leaveBasin();action('continue');return}
 if(e.data==='ready'){clearBasinBoot();$('travel').hidden=true;frame3D.style.visibility='visible';frame3D.focus()}
 if(e.data==='home'||e.data==='next'){leaveBasin();if(e.data==='next')action('continue')}
});
memory.mute=readSlot('trial-muted',memory.mute);soundUI();refreshHome();
function home(){releaseRig();refreshHome();
 hidePanel();$('atlas').hidden=true;state='home';$('home').hidden=false;$('hud').hidden=canvas.hidden=$('pause').hidden=true;$('expand').hidden=!full;G=null;syncTouch()
}
let selection=0;
const positions=[[15,67],[31,40],[51,67],[67,35],[88,53]];
function worldMap(i=selection){
 home();state='map';selection=i;$('home').hidden=true;$('atlas').hidden=false;
 const pins=numbered=>names.map((title,n)=>'<button aria-label="'+title+'" aria-pressed="'+(i===n)+'" data-a="pin'+n+'" style="left:'+positions[n][0]+'%;top:'+positions[n][1]+'%">'+(n+1)+(numbered?'':stars(memory.stars[n]))+'</button>').join('');
 $('pins').innerHTML=pins(false);$('choices').innerHTML=pins(true);
 $('vista').style.backgroundPosition=matchMedia('(max-aspect-ratio:7/5)').matches?positions[i][0]+'% center':'50% 50%';
 $('tally').innerHTML=svg('star')+starCount()+'/15';
 $('levelname').textContent=names[i];$('target').src=targetFile(i);
 $('objective').textContent=i===4?'Catch 10 gems to stop the Dust Devil.':'Collect '+goals[i]+' × '+sp[i]+'  •  '+(memory.scores[i]?'Best '+fmt(memory.scores[i]):['Easy','Normal','Fast','Expert'][i]);
 $('launch').textContent=i===4?'Face boss':'Start run'
}
function closet(){
 panel('Outfits','<div class="outfits">'+skins.map((id,n)=>'<button data-a="wear'+n+'" aria-pressed="'+(n===memory.skin)+'"><img alt="" src="'+id+'-icon.webp">'+labels[n]+'<small>'+(memory.skin===n?'Equipped':starCount()<cost[n]?cost[n]+' stars':'Equip')+'</small></button>').join('')+'</div><p id="perk">Earn a star for each goal</p><p class="foot">Fill the order, finish without a hit, and collect three extra targets. Your best rating on each route counts.</p>'+button('close','Done'),starCount()+' of 15 stars',true)
}
window.addEventListener('resize',()=>{if(state==='map'&&$('overlay').hidden)worldMap()});
function pause(){
 if(state!=='run'&&state!=='start')return;
 tap=null;origin=state;state='pause';
 panel('Paused','<p>'+sp[G.i]+' &nbsp; '+G.harvest+' / '+G.goal+'</p>'+button('resume','Resume')+button('retry','Restart route','plain')+button('home','Main menu','plain'),names[G.i])
}
function action(a){
 enableAudio();if(a!=='sound')tone(440,.115,'triangle',.19,0,675);
 if(a.startsWith('pin'))return worldMap(+a.slice(-1));
 if(a.startsWith('wear')){
  const n=+a.slice(-1);
  if(starCount()<cost[n]){$('perk').textContent='Earn '+(cost[n]-starCount())+' more stars to unlock '+labels[n]+'.';return}
  memory.skin=n;save();chime([533,799,1056]);closet();return
 }
 if(/^go[0-4]$/.test(a))return runRoute(+a.slice(-1));
 if(/^route[0-4]$/.test(a))return start(Number(a.slice(-1)));
 switch(a){
 case 'daily':return raceBrief();
 case 'race':return runRoute(challenge.i,0,challenge);
 case 'continue':if(!memory.whistle&&!progress().started)return enterBasin('strike');if(progress().action==='journal')home();return action(progress().action);
 case 'journal':return journal();
 case 'hollow':{
  const h=readSlot('trial-hollow',{});
  panel('Lantern Hollow','<p>Three moths slipped out of Pip’s lantern. Follow them across the river before they disappear into the dark.</p><p class="foot">Hold '+(touch()?'the jump button':'Space')+' to aim. Release in green to land. Gold caps save your progress.</p><p class="yellow">'+(h.unlocked?'Double jump unlocked · Best '+fmt(h.best||0):'Rescue all three to unlock a second jump in Story.')+'</p>'+button('leapIn',h.checkpoint?'Continue · '+h.checkpoint/4+' of 3 moths':'Enter the hollow')+button('home','Main menu','plain'),'Side quest');return
 }
 case 'leapIn':return enterBasin('hollow');
 case 'retryBasin':if(basinRetry)return enterBasin(basinRetry);return;
 case 'strike':case 'wild':case 'orchard':case 'encore':case 'library':case 'story':case 'boss':return enterBasin(a);
 case 'cancel':return leaveBasin();
 case 'atlas':worldMap();break;
 case 'launch':start(selection);break;
 case 'closet':closet();break;
 case 'sound':memory.mute=!memory.mute;try{localStorage.setItem("trial-muted",JSON.stringify(memory.mute))}catch{}save();enableAudio();soundUI();tone(685);break;
 case 'expand':(document.fullscreenElement?document.exitFullscreen():document.documentElement.requestFullscreen()).catch(()=>{});break;
 case 'help':
  panel('How to play','<p>Continue follows all eight stages. In Story, follow gold rings to the next signal. In Boss Rush, jump the wave and pulse when the eye turns gold.</p><div class="row">'+badge(0)+'<div>Collect the glowing target. Chain matches for up to 5× points. In the gorge, gems strike the boss.</div></div><div class="row"><img alt="" src="3.webp"><div>Jump crates and fireballs. Jump again for height or press ↓ / SLAM in midair to smash a row. Jump at blue bells in any lane. A full set on a winning run shields you in 3D fights. Winged hearts heal you.</div></div><div class="row">'+svg('orb')+'<div>10 golden spores trigger Spore Rush. Smash crates and pull in every pickup for 5 seconds.</div></div><p>'+(touch()?'Use the arrow buttons and Jump, or swipe to steer and tap the trail to jump.':'Use ← and → or A and D to steer.<br>Space or ↑ jumps. Esc pauses.')+'</p>'+button('play','Play')+'<p class="foot">Inspired by <a href="https://www.youtube.com/@SouthwestMushrooms" target="_blank" rel="noopener">Southwest Mushrooms on YouTube</a><br><a href="privacy.html">Privacy &amp; support</a></p>','',true);break;
 case 'records':
  panel('Records','<p class="foot">'+progress().total+'/8 stages · '+progress().paths.length+'/2 endings · Boss best '+fmt(Number(readSlot('trial-rush-best',0)))+'</p>'+names.map((n,i)=>'<div class="row">'+badge(i)+'<div>'+n+' · ♫ '+memory.bells[i]+'/3'+stars(memory.stars[i])+'<span class="foot">'+(memory.won[i]?film(i):'Open')+'</span></div><strong>'+fmt(memory.scores[i])+'</strong></div>').join('')+'<p>Best total &nbsp; '+fmt(memory.best)+'</p>'+button('close','Back'),' ',true);break;
 case 'close':hidePanel();focusReturn?.focus();break;
 case 'play':return action('continue');
 case 'pause':pause();break;
 case 'resume':hidePanel();state=origin;syncTouch();last=performance.now();schedule();break;
 case 'retry':runRoute(G.i,G.base,G.race);break;
 case 'next':start(G.i+1,G.base+G.score);break;
 case 'again':start(0);break;
 case 'reload':location.reload();break;
 case 'home':home();break
 }
}
document.addEventListener('click',e=>{let b=e.target.closest('button');if(b&&(!$('overlay').hidden&&!b.closest('#box')))return;if(b?.dataset.a)action(b.dataset.a)});
document.addEventListener('visibilitychange',()=>{if(document.hidden){pause();audio?.suspend().catch(()=>{})}});
window.addEventListener('blur',pause);
let challenge=null;
function dailyTrack(date=new Date()){
 const day=Math.floor((date.getTime()-7*3600000)/86400000);
 return {day,i:day%5,seed:(day^0x31bbad3)>>>0}
}
function seeded(seed){
 return ()=>((seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296)
}
function previousRace(r){
 const v=memory.fastest;
 return v?.day===r.day&&Number.isFinite(v.time)&&Array.isArray(v.line)&&v.line.length>1?v:null
}
function raceBrief(){
 challenge=dailyTrack();
 const i=challenge.i,best=previousRace(challenge);
 panel('Daily race','<p>'+(best?'Chase your ghost. Beat '+best.time.toFixed(2)+' seconds.':'Set a time, then race your own ghost.')+'</p><div class="row">'+badge(i)+'<div>Collect '+goals[i]+' targets and reach the finish. Chain matches to accelerate. Smash crates for a speed boost.</div></div><p class="foot">A new course at midnight in Phoenix. Your fastest run stays on this device.</p>'+button('race',best?'Race my ghost':'Set my time')+button('home','Main menu','plain'),names[i])
}
function raceResult(g,win){
 const prev=previousRace(g.race),newBest=win&&(!prev||g.clock<prev.time);
 if(newBest){
  memory.fastest={day:g.race.day,time:g.clock,line:g.line};save()
 }
 chime(win?[523,659,784,1047]:[392,330,247]);
 const diff=prev&&win?Math.abs(prev.time-g.clock).toFixed(2)+' s '+(newBest?'faster':'behind'):'';
 panel(!win?(g.hp===0?'Out of hearts':'Missed the target'):newBest?(prev?'New best!':'Ghost recorded'):'Finish line',
  '<div class="result">'+g.clock.toFixed(2)+' s</div><p>'+g.harvest+' / '+g.goal+' targets · '+g.smashes+' smashed</p><p class="foot">'+(diff||(win?'Your ghost is ready.':'Jump, then slam to hold your speed.'))+'</p>'+button('retry',win?'Race again':'Try again')+button('home','Main menu','plain'),'Daily race · '+names[g.i])
}
function raceStep(g,dt){
 g.clock+=dt;
 const t=g.clock*10;
 if(t>=g.line.length)g.line.push([round(g.z*10),round(g.x*100),round(jumpHeight()*100)]);
 const pace=$('pace'),ghost=g.ghost;
 if(ghost){
  const a=ghost.line[Math.min(floor(t),ghost.line.length-1)],b=ghost.line[Math.min(floor(t)+1,ghost.line.length-1)],k=t%1;
  const lerp=j=>a[j]+(b[j]-a[j])*k;
  g.echo={x:lerp(1)/100,y:lerp(2)/100,z:lerp(0)/10-g.z}
 }
 const lead=g.echo?-g.echo.z:0;
 pace.textContent=g.clock.toFixed(1)+' s  ·  '+(!ghost?'Set a time':g.clock>=ghost.time?'Ghost finished':abs(lead)<.5?'Neck and neck':abs(lead).toFixed(1)+' m '+(lead>0?'ahead':'behind'))
}
function drawGhost(g){
 const e=g.echo;if(!e||e.z< -1.5||e.z>55||g.clock>=g.ghost.time)return;
 const p=point(e.x,e.z,e.y),w=p.s*U,f=e.y>.04?29:floor(g.age*50)%24;
 ctx.save();ctx.globalAlpha=.42;ctx.globalCompositeOperation='lighter';
 ctx.drawImage(halo,p.x-w*.71,p.y-w*1.2,w*1.42,w*1.42);
 ctx.drawImage(imgs[skins[memory.skin]],f%8*320,floor(f/8)*320,320,320,p.x-w*.5,p.y-w*.94,w,w);
 ctx.restore()
}
function makeCourse(i,random=Math.random){
 const list=[],add=(z,x,type)=>list.push({z,x,type});
 const space=[14,13,12.6,13.4,14.8][i],n=[24,32,40,44,44][i];let lane=0,prev=0;
 for(let k=0;k<n;k++){
  let z=24+k*space;
  const barrier=k%8===5||i>=2&&k%8===3;
  if(k===11&&i<2||k===17||k===33){add(z,(lane+1)%3-1,'heal');continue}
  if(i===4&&k%4===0&&k>0){
   lane=lane===0?(random()<.5?-1:1):0;
   for(let a=-1;a<=1;a++)add(z,a,a===lane?i:'rock');
   continue
  }
  if(barrier){for(let j=-1;j<=1;j++)add(z,j,i===4?'rock':'crate');list.at(-1).wall=true;continue}
  prev=lane;lane=k<2?0:k===2?-1:k===4?1:clamp(lane+(random()<.5?-1:1),-1,1);
  if(k%2===0){
   add(z,lane,i);
   if(k>2) add(z,lane===0?(random()<.5?-1:1):0,i===4?'rock':(i+1+floor(random()*2))%4)
  }else{
   lane=prev;
   for(let j=-1;j<=1;j++)if(j!==lane&&(k===3||i>=2||random()<.52)&&k!==1)add(z,j,i===4?'rock':'crate');
   for(let d=-1;d<=1;d++)add(z+d*3.3,lane,'orb')
  }
 }
 add(24+n*space,0,'finish');return list
}
function start(i,base=0){
 if(state==='load')return;
 if(state==='pause'||memory.won[i])return runRoute(i,base);
 const [title,story,rule]=dispatch[i];
 panel(title,'<p>'+story+'</p><div class="row">'+badge(i)+'<div>'+rule+'</div></div>'+button('go'+i,i===4?'Face the Dust Devil':'Start run')+button('home','Main menu','plain'),names[i])
}
async function runRoute(i,base=0,race=null){
 if(state==='load')return;state='load';hidePanel();
 panel('Getting ready','<p>Loading the trail…</p>');
 try{await loadRoute(i)}catch{state='error';panel('Trail unavailable','<p>Some game art could not load.</p>'+button(race?'race':'launch','Try again')+button('home','Main menu','plain'));selection=i;return}
 hidePanel();tap=null;
 let list=makeCourse(i,race?seeded(race.seed):Math.random);
 const walls=list.filter(o=>o.wall);
 const selected=[walls[0],walls[floor(walls.length/2)],walls.at(-1)];
 for(const w of selected)list.push({type:'bell',z:w.z,x:0});
 if(i>=3){
  for(let j=0;j<walls.length;j+=2)list.push({type:'strike',z:walls[j].z+6,x:0});
 }
 if(i===2)for(const o of list)if(o.type===i&&o.z>60)o.drift=true;
 list.sort((a,b)=>a.z-b.z);
 selection=i;$('atlas').hidden=true;
 $('pace').hidden=!race;$('pace').textContent=race?'Daily race':'';
 G={race,line:[[0,0,0]],clock:0,ghost:race?previousRace(race):null,kick:0,bells:0,slam:0,smashes:0,cool:0,freeze:0,i,base,list,len:list.at(-1).z,goal:goals[i],score:0,chain:0,hits:0,air:false,launchHeight:0,bolts:[],pops:[],anger:0,harvest:0,hp:3,z:0,x:0,lane:0,tilt:0,jump:0,inv:0,flash:0,power:0,rush:0,age:0,speed:[13.2,14.1,15.2,15.8,16.8][i],dust:[],cue:'',cueTime:0,shake:0,tick:-1,trail:0};
 $('home').hidden=$('expand').hidden=true;canvas.hidden=$('hud').hidden=$('pause').hidden=false;
 $('specimen').src=targetFile(i);$('species').textContent=sp[i];
 $('tips').textContent=touch()?'Swipe up to jump, down to slam':'← → Steer   •   Space Jump   •   ↓ Slam';
 if(i===4)$('tips').textContent='Catch the gems  •  Jump the fireballs';state='start';prepareRig();syncTouch();resize();hud();beat=0;next=0;last=performance.now();schedule()
}
function hud(){
 $('bells').textContent='♫  '+G.bells+' / 3';
 $('combo').hidden=G.chain<2;$('combo').textContent=Math.min(5,G.chain)+'× combo';
 $('hearts').innerHTML=[0,1,2].map(n=>svg('heart',n>=G.hp?'lost':'')).join('');
 $('score').textContent=fmt(G.score+G.base);$('quota').textContent=G.harvest+' / '+G.goal+(G.harvest>=G.goal?' ✓':'');
 $('power').textContent=G.rush>0?'RUSH':G.power+'/10';
}
function finish(win){
 state='over';const g=G,old=memory.best;
 if(g.race)return raceResult(g,win);
 const prior=starCount(),rating=win?1+Number(g.hits===0)+Number(g.harvest>=g.goal+3):0;
 if(win){memory.bells[g.i]=Math.max(memory.bells[g.i],g.bells);g.score+=g.hp*150;memory.won[g.i]=true;memory.stars[g.i]=Math.max(memory.stars[g.i],rating)}
 let unlocked=cost.findIndex(c=>prior<c&&starCount()>=c);haptic(win?'win':'hit');
 memory.scores[g.i]=Math.max(memory.scores[g.i],g.score);memory.best=Math.max(old,g.score+g.base);save();
 chime(win?[523,659,784,1047,1318]:[392,330,247,196],.12);
 panel(win?(g.i===4?'Storm cleared!':'Cargo secured!'):g.hp===0?'Out of hearts':'Short harvest',
 (win?stars(rating)+'<p>'+replies[g.i]+'</p>':'')+'<p class="foot">♫ '+g.bells+'/3 bells · '+g.smashes+' smashed'+(win&&g.bells===3?' · Guardian shield earned':'')+'</p>'+(unlocked>0?'<p class="yellow">New outfit unlocked · '+labels[unlocked]+'</p>':'')+'<div class="result">'+badge(g.i)+g.harvest+' / '+g.goal+'</div><p>'+sp[g.i]+' &nbsp; • &nbsp; '+fmt(g.score+g.base)+' points</p>'+
 (win?'<p class="foot">+'+g.hp*150+' heart bonus'+(g.score+g.base>old?' &nbsp; • &nbsp; New best!':'')+'</p>':'<p class="foot">'+(g.hp===0?'Jump over a full row of crates.':'Follow the glowing rings to fill the order.')+'</p>')+
 (win?button('continue',progress().next<0?'Journey complete':'Continue · '+progress().name):button('retry','Try again'))+button('home','Main menu','plain')+button('atlas','Arcade map','plain')+(win?'<p class="foot">'+film(g.i)+'</p>':''),names[g.i])
}
function steer(d){
 if(state!=='run'&&state!=='start')return;
 if(d===2){slam();return}
 if(d){G.lane=clamp(G.lane+d,-1,1);tone(210,.12,'sine',.085,0,340)}
 else if(state==='start'&&G.age>1.16){G.bufferJump=true}
 else if(state==='run'&&(!G.jump||!G.air&&G.jump>.11)){
  G.air=G.jump>0;G.launchHeight=jumpHeight();G.jump=.001;
  if(G.air)burst(G.x,'#adfff9',15,G.launchHeight);
  haptic('jump');tone(G.air?490:240,.24,'triangle',.2,0,G.air?1260:830)
 }
}
document.addEventListener('keydown',e=>{
 if(e.altKey||e.ctrlKey||e.metaKey||state==='basin')return;
 const k=e.key.toLowerCase();
 if(!$('overlay').hidden){
  if(k==='tab'){const items=[...$('box').querySelectorAll('a,button')];let n=items.indexOf(document.activeElement);items[(n+(e.shiftKey?-1:1)+items.length)%items.length]?.focus();e.preventDefault()}
  if(k==='escape'||(k==='p'&&state==='pause')){if(state==='pause')action('resume');else if($('box').querySelector('.close'))action('close')}
  return
 }
 if(state==='map'){
  if(k==='escape')home();
  if(k==='arrowleft'||k==='arrowright')worldMap((selection+(k==='arrowleft'?4:1))%5);
  if((k==='enter'||k===' ')&&document.activeElement.tagName!=='BUTTON'){e.preventDefault();action('launch')}return
 }
 if(state==='basin')return;
 if(state==='home'){if((k==='enter'||k===' ')&&!e.repeat&&document.activeElement.tagName!=='BUTTON'){e.preventDefault();action('continue')}return}
 if(e.repeat)return;
 if(k==='escape'||k==='p'){action('pause');return}
 let d={arrowdown:2,s:2,arrowleft:-1,a:-1,arrowright:1,d:1,' ':0,arrowup:0,w:0}[k];
 if(d!==undefined){e.preventDefault();steer(d)}
});
const touchControls=$('touchControls');
function syncTouch(){
 touchControls.hidden=!touch()||!$('overlay').hidden||(state!=='start'&&state!=='run');
}
window.addEventListener('resize',syncTouch);
// Act on contact rather than release. Let keyboard and assistive input use click.
function controlMove(e){
 if(touchControls.hidden||!$('overlay').hidden)return;
 const button=e.target.closest('[data-move]');
 if(!button||!touchControls.contains(button))return;
 if(e.type==='pointerdown'){if(e.button!==0)return;e.preventDefault()}
 else if(e.detail!==0)return;
 enableAudio();steer(Number(button.dataset.move));
}
touchControls.addEventListener('pointerdown',controlMove);
touchControls.addEventListener('click',controlMove);
let tap=null;
canvas.onpointerdown=e=>{if(tap||e.button!==0)return;enableAudio();canvas.setPointerCapture(e.pointerId);tap={x:e.clientX,y:e.clientY,id:e.pointerId}};
canvas.onpointermove=e=>{
 if(!tap||tap.id!==e.pointerId)return;let x=e.clientX-tap.x,y=e.clientY-tap.y;
 if(Math.max(abs(x),abs(y))>22){if(abs(x)>abs(y))steer(Math.sign(x));else steer(y<0?0:2);tap=null}
};
canvas.onpointerup=e=>{if(tap?.id!==e.pointerId)return;tap=null;steer(0)};
canvas.onpointercancel=canvas.onlostpointercapture=e=>{if(tap?.id===e.pointerId)tap=null};
function cue(text,t=1){G.cue=text;G.cueTime=t}
function burst(x,color,count,height=.55){
 for(let i=0;i<count;i++)G.dust.push({x,y:height,z:0,vx:Math.random()*3.4-1.7,vy:Math.random()*2.6,vz:Math.random()*4-2,life:Math.random()*.36+.28,color,r:.012+Math.random()*.027})
}
function jumpHeight(){return G.jump?G.launchHeight*(1-G.jump/.86)+(G.air?.96:1.27)*sin(PI*G.jump/.86):0}
function pop(txt,col='#fffbd3'){G.pops.push({txt,col,x:G.x,y:jumpHeight()+.86,life:.66})}
const danger=o=>o.type==='crate'||o.type==='rock';
function slam(){
 const g=G;
 if(state!=='run'||g.cool>0)return;
 if(!g.jump){cue('Jump first!',.52);return}
 g.jump=0;g.air=false;g.cool=.65;g.slam=.38;g.shake=.14;
 burst(g.x,'#55fff2',24,.15);tone(230,.27,'triangle',.42,0,36);haptic('jump');
 let count=0;
 for(const o of g.list){
  if(o.done||o.z<g.z-.9||o.z>g.z+g.speed*.52)continue;
  if(o.type==='bell')o.rung=true;
  if(!danger(o))continue;
  o.done=o.collected=true;count++;burst(o.x,'#ffd07c',10)
 }
 if(count){
  g.kick=1.2;g.smashes+=count;g.score+=count*120;g.freeze=.055;
  pop('SMASH +'+count*120,'#86fff0');
  if(g.rush<=0){g.power+=count;if(g.power>=10){g.power=0;g.rush=5;cue('SPORE RUSH!');chime([659,784,988,1318])}}
  hud()
 }
}
function update(dt){
 let g=G;
 if(state==='run'&&g.race)raceStep(g,dt);
 if(g.freeze>0){g.freeze-=dt;return}
 g.slam-=dt;g.cool-=dt;
 g.age+=dt;const dx=clamp(g.lane-g.x,-dt*6.9,dt*6.9);g.x+=dx;g.tilt+=(dx/dt*.031-g.tilt)*Math.min(1,dt*11);
 if(state==='start'){
  const k=floor(g.age/.49);
  if(k!==g.tick){g.tick=k;tone(k<3?475:940,.19,'triangle',.24);cue(k===0?names[g.i]:k<3?String(3-k):'GO!',.62)}
  if(k>=3){state='run';g.age=0;if(g.bufferJump)steer(0)}return
 }
 music();g.anger-=dt;
 for(const o of g.list){
  if(o.done)continue;
  const eta=(o.z-g.z)/g.speed;
  if(eta>4.2)break;
  if(o.type==='strike'&&g.i===4&&g.harvest>=g.goal){o.done=true;continue}
  if(o.drift){o.end??=o.x;o.x=o.end+(o.end===1?-1:1)*clamp((eta-1.04)/1.5)}
  if(o.type==='strike'&&!o.locked&&eta<1.6){
   o.x=g.lane;o.locked=true;tone(185,.45,'sawtooth',.045,0,340)
  }
 }
 
 for(let shot of g.bolts)shot.t+=dt*2.5;
 g.bolts=g.bolts.filter(shot=>shot.t<1);
 for(let p of g.pops)p.life-=dt;
 g.pops=g.pops.filter(p=>p.life>0);
 g.cueTime-=dt;g.inv-=dt;g.flash-=dt;g.shake-=dt;
 if(g.rush>0){g.rush-=dt;if(g.rush<=0){for(let o of g.list)if(danger(o)&&!o.done&&o.z-g.z<g.speed*.78)o.charged=true;hud()}}
 const wall=g.list.find(o=>o.wall&&!o.charged&&!o.done&&o.z>g.z);
 const bell=g.list.find(o=>o.type==='bell'&&!o.done&&o.z>g.z);
 if(bell&&bell.z-g.z<g.speed*.7&&!g.jump&&!bell.rung)cue('JUMP!',.14);
 if(wall&&wall.z-g.z<g.speed*.72&&g.rush<=0&&g.inv<=0&&!g.jump)cue('JUMP!',.15);
 const alarm=g.list.find(o=>o.type==='strike'&&o.locked&&!o.done);
 if(alarm&&alarm.z-g.z<g.speed*.86&&abs(alarm.x-g.x)<.55)cue('DODGE!',.18);
 if(g.jump&&g.cool<=0&&wall&&wall.z-g.z<g.speed*.5&&wall.z>g.z+.8&&!alarm)cue(touch()?'SLAM!':'↓ SLAM!',.16);
 g.kick=Math.max(0,g.kick-dt);
 const acceleration=g.race?1+Math.min(.12,.025*g.chain)+(g.kick>0?.19:0)+(g.rush>0?.12:0):1;
 g.z+=dt*g.speed*(1+.1*g.z/g.len)*acceleration;
 if(g.jump>0){g.jump+=dt;if(g.jump>=.86){g.jump=0;g.air=false;burst(g.x,'#ffe7a0',9,.04)}}
 g.trail+=dt;
 if(g.trail>.036){g.trail=0;if(!g.jump||g.rush>0)burst(g.x+(Math.random()-.5)*.24,g.rush>0?'#7efff2':'#ffdfa6',1,jumpHeight()+.02)}
 for(let p of g.dust){p.life-=dt;p.x+=p.vx*dt;p.y+=p.vy*dt;p.vy-=dt*5;p.z+=(p.vz-5)*dt}
 g.dust=g.dust.filter(p=>p.life>0&&p.y>0);
 for(const o of g.list){
  if(o.done)continue;
  let dz=o.z-g.z;if(dz>2.6)break;
  if(o.type==='finish')continue;
  if(o.type==='bell'){
   if(dz< -1.6)o.done=true;
   else if(abs(dz)<1.55&&(jumpHeight()>.48||o.rung)){
    o.collected=o.done=true;g.bells++;g.score+=500;burst(g.x,'#74faff',24,1.2);
    chime([660,880,1320,1760].slice(0,1+g.bells));pop('♫ +500','#87ffff');hud()
   }
   continue
  }
  if(o.type==='strike'){
   if(dz>0)continue;
   o.done=true;
   if(abs(g.x-o.x)>.54){g.score+=250;pop('DODGE +250');hud();continue}
   if(g.inv>0||g.rush>0)continue;
   g.hits++;g.chain=0;g.hp--;g.inv=1.45;g.flash=.4;g.shake=.28;haptic('hit');tone(160,.26,'sawtooth',.14,0,39);hud();
   if(!g.hp){finish(false);return}continue
  }
  const hit=danger(o),boost=g.rush>0||o.charged,range=boost&&!hit?2.5:hit?.78:1.38;
  if(dz< -range){if(o.type===g.i){g.chain=0;hud()}o.done=true;continue}
  if(dz>range||abs(g.x-o.x)>(boost&&!hit?3:hit?.53:.49))continue;
  if(hit&&!boost&&(jumpHeight()>.48||g.inv>0)){o.done=true;continue}
  o.done=true;o.collected=true;
  if(hit){
   if(boost){burst(o.x,'#ffb633',18);g.score+=60;tone(160,.18,'triangle',.22,0,55)}
   else{g.hits++;g.chain=0;haptic('hit');g.hp--;g.inv=1.45;g.flash=.4;g.shake=.28;burst(g.x,'#ff6b31',16);tone(160,.26,'sawtooth',.14,0,39);if(!g.hp){hud();finish(false);return}}
  }else if(o.type==='heal'){
   if(g.hp<3){g.hp++;pop('+1 heart','#ffd2c0')}else{g.score+=300;pop('+300')}
   burst(g.x,'#ff6b66',20);chime([660,880,1175,1397]);
  }else if(o.type==='orb'){
   g.score+=25;burst(g.x,'#ffef68',6);tone(710+46*g.power,.18,'sine',.26);
   if(!boost&&++g.power===10){g.power=0;g.rush=5;cue('SPORE RUSH!',1.2);chime([659,784,988,1318])}
  }else if(o.type===g.i){
   g.harvest++;g.chain++;const pts=200*Math.min(5,g.chain);g.score+=pts;pop('+'+pts);haptic('pick');
   if(g.i===4&&g.harvest<=g.goal){g.bolts.push({t:0,x:g.x,height:jumpHeight()});g.anger=.68;tone(450,.24,'triangle',.17,0,1600)}
   burst(g.x,'#60fff0',22);chime([660,880,1320],.055);
   if(g.harvest===g.goal){cue(g.i===4?'Storm cleared!':'Cargo secured!',1.1);chime([659,880,1108,1320])}
  }else{g.score+=50;burst(g.x,'#f6c395',8);tone(493)}
  hud()
 }
 if(g.z>=g.len)finish(g.harvest>=g.goal)
}
// Forward projection in lane widths. The track bends relative to the current tangent.
let quality=1,lag=0,smooth=0;
let W,H,L,U,Y,F,offset,wind,road,nightRoad,glow,orb,shadow,halo,vignette;
function buffer(w,h,f){let c=document.createElement('canvas');c.width=w;c.height=h;f(c.getContext('2d'),w,h);return c}
function radial(colors){
 return buffer(160,160,c=>{let g=c.createRadialGradient(80,80,0,80,80,80);colors.forEach(([s,col])=>g.addColorStop(s,col));c.fillStyle=g;c.fillRect(0,0,160,160)})
}
function buildArt(){
 glow=radial([[0,'#ffffd5'],[.13,'#fff3accc'],[.4,'#ffb01877'],[1,'#ff720000']]);
 halo=radial([[0,'#fcfff9'],[.38,'#ffffc0a6'],[.63,'#fff98c90'],[1,'#ffe73700']]);
 shadow=radial([[0,'#36172cba'],[.45,'#41112888'],[1,'#46122900']]);
 orb=buffer(200,200,c=>{
  c.drawImage(glow,0,0,200,200);let g=c.createRadialGradient(90,84,2,100,100,44);
  g.addColorStop(0,'#ffff9b');g.addColorStop(.62,'#ffca0d');g.addColorStop(.88,'#fe7904');g.addColorStop(1,'#ffde24');
  c.beginPath();c.arc(100,100,43,0,PI*2);c.fillStyle=g;c.fill();c.lineWidth=5;c.strokeStyle='#fffdb6';c.stroke();
  c.fillStyle='#fffde3';c.beginPath();c.moveTo(100,64);c.quadraticCurveTo(106,94,134,100);c.quadraticCurveTo(106,106,100,136);c.quadraticCurveTo(94,106,66,100);c.quadraticCurveTo(94,94,100,64);c.fill()
 });
 road=buffer(3072,1024,c=>{
  for(let j=0;j<3;j++)c.drawImage(imgs.sand,j*1024,0);
  // Blend in the wheel tracks and shoulders before projecting the surface.
  let g=c.createLinearGradient(0,0,3072,0);
  for(let j=-6;j<=6;j++){
   let stops=['#ffe79835','#97422026','#ffdf8c27','#6a241487','#50152a9c','#6630238f','#55241ba8'];
   g.addColorStop((j+6)/12,stops[abs(j)])
  }c.fillStyle=g;c.fillRect(0,0,3072,1024);
  c.strokeStyle='#ffe09790';c.lineWidth=9;c.setLineDash([100,54]);
  for(let n of [-1,1]){c.beginPath();c.moveTo(1536+n*256,0);c.lineTo(1536+n*256,1024);c.stroke()}
  for(let j=0;j<1600;j++){
   let x=Math.random()*3072,y=Math.random()*1024,r=(1+Math.random()*6)*(abs(x-1536)>735?2:.53);
   c.fillStyle='#7b361841';c.fillRect(x-r,y+1,r*2,r*.8);c.fillStyle='#ffdf97a8';c.fillRect(x-r,y-r*.3,r*2,r*.6)
  }
 });
 nightRoad=buffer(3072,1024,c=>{c.drawImage(road,0,0);c.globalCompositeOperation='multiply';c.fillStyle='#8154ae';c.fillRect(0,0,3072,1024);c.globalCompositeOperation='screen';c.fillStyle='#0b1445';c.fillRect(0,0,3072,1024)})
}
function resize(){
 if(!G||!imgs.sand)return;
 let dpr=Math.min(devicePixelRatio||1,2,2050/Math.max(innerWidth,innerHeight))*quality;
 W=canvas.width=round(innerWidth*dpr);H=canvas.height=round(innerHeight*dpr);
 L=Math.min(H*.265,W*.282);U=Math.min(H*.264,L*1.17);Y=H*(W<H?.305:.292);F=H*(W<H?.82:.855)-Y;
 if(!road)buildArt();
 vignette=buffer(W,H,c=>{const v=c.createRadialGradient(W*.5,H*.44,Math.min(W,H)*.22,W*.5,H*.44,Math.hypot(W*.52,H*.6));
 v.addColorStop(0,'#26092100');v.addColorStop(.7,'#240e220e');v.addColorStop(1,'#1b072577');c.fillStyle=v;c.fillRect(0,0,W,H)})
}
window.addEventListener('resize',resize);
function bend(z){return wind*z*z/(z+34)*.061}
function point(x,z,h=0){
 let s=11/(11+z);return {x:W*.5+(x-offset+bend(z))*s*L,y:Y+s*(F-h*U),s}
}
function backdrop(){
 const night=G.i===2||G.i===3,bg=imgs[skies[G.i]];
 let bh=Math.max(H*.645,W*.314),bw=Math.max(bh*1.777,W*1.18);
 let top=Y+H*.08-bh*.69;
 if(night&&W>H*1.6){top=Y+H*.08-bh*.62}
 ctx.drawImage(bg,(W-bw)*.5-wind*.033*bw,top,bw,bh);
 const sand=night?nightRoad:road;
 let begin=Y+F*11/91;
 ctx.fillStyle=night?'#492145':'#864828';ctx.fillRect(0,begin,W,H-begin);
 let step=Math.max(1,round(H/(quality<.85?235:360)));
 for(let y=Math.floor(begin);y<H+step;y+=step){
  const scale=(y-Y)/F,z=11/scale-11,span=6*scale*L;
  let x=W/2+(bend(z)-offset)*scale*L,sy=1023-((G.z+z+30)*256%1024);
  let dh=clamp(11*step*256/(F*scale*scale),1,70);
  ctx.drawImage(sand,0,Math.min(1024-dh,sy),3072,dh,x-span/2,y,span,step+.3)
 }
 if(G.i>=3){ctx.fillStyle=G.i===3?'#1a359864':'#aa18396b';ctx.fillRect(0,begin,W,H-begin)}
 let haze=ctx.createLinearGradient(0,begin,0,Y+F*.53);haze.addColorStop(0,G.i===3?'#5cecffff':night?'#d98b969e':'#ffde90cb');haze.addColorStop(1,'#fb997100');ctx.fillStyle=haze;ctx.fillRect(0,begin,W,F*.53)
}
function beam(x1,y1,x2,y2,w,col){
 ctx.beginPath();ctx.moveTo(x1,y1);ctx.lineTo(x2,y2);ctx.strokeStyle=col;ctx.lineWidth=Math.max(.65,w);ctx.stroke()
}
function drawShadow(x,y,w,a=1){ctx.globalAlpha*=a;ctx.drawImage(shadow,x-w*.65,y-w*.15,w*1.3,w*.3);ctx.globalAlpha/=a}
function sprite(i,x,y,w,flip=false){
 const img=imgs[i],h=img.height*w/img.width;
 if(x<-w*.6||x>W+w*.6||y-h>H)return;
 if(flip){ctx.save();ctx.translate(x,0);ctx.scale(-1,1);ctx.drawImage(img,-w/2,y-h,w,h);ctx.restore()}
 else ctx.drawImage(img,x-w/2,y-h,w,h)
}
function pole(z,k){
 if(G.i>=3)return;const g=G,inside=g.i===1&&k%9!==0,lamps=g.i===2&&k%3===0;
 let s=11/(11+z),w=L*s,h=U*s;
 if(z<-4||s<.128)return;
 for(let a of [-1,1]){
  let q=point(1.68*a,z),p=point(1.68*a,z+5);
  const x=q.x,y=q.y;
  if(a<0&&p.x<0||a>0&&p.x>W)continue;
  for(let elev of [.15,.38]){
   let y1=y-elev*h,y2=p.y-elev*p.s*U;
   beam(x,y1,p.x,y2,.064*w,'#6d3422');beam(x,y1-w*.02,p.x,y2-w*.02,.019*w,'#e99f55')
  }
  let ph=(inside?1.45:lamps?2.02:.55)*h;
  let grad=ctx.createLinearGradient(x-w*.05,0,x+w*.05,0);
  grad.addColorStop(0,'#633826');grad.addColorStop(.48,'#b3622d');grad.addColorStop(.86,'#62301b');grad.addColorStop(1,'#331926');
  ctx.fillStyle=grad;ctx.fillRect(x-.05*w,y-ph,w*.1,ph);
  ctx.fillStyle='#ffca78';ctx.fillRect(x-w*.053,y-ph,w*.106,w*.023);
  ctx.fillStyle='#512e29';ctx.fillRect(x-w*.053,y-ph+.046*h,w*.106,.035*w)
 }
 let c=point(0,z);
 if(inside){
  for(let j=0;j<2;j++){
   ctx.strokeStyle=j?'#f5ca8c':'#294e51';ctx.lineWidth=w*(j?.025:.066);
   ctx.beginPath();ctx.ellipse(c.x,c.y-1.45*h+j*h*.015,1.68*w,.91*h,0,PI,2*PI);ctx.stroke()
  }
 }
 if(lamps||inside&&k%2===0){
  let y=c.y-(inside?1.5:2)*h;
  ctx.beginPath();ctx.moveTo(c.x-1.68*w,y);ctx.quadraticCurveTo(c.x,y+.52*h,c.x+1.68*w,y);ctx.strokeStyle='#2c2332';ctx.lineWidth=w*.009;ctx.stroke();
  for(let b=-4;b<=4;b++){
   let xx=c.x+b*.36*w,yy=y+h*(.31-.012*b*b);ctx.drawImage(glow,xx-w*.19,yy-w*.19,w*.38,w*.38);
   ctx.beginPath();ctx.arc(xx,yy,.033*w,0,PI*2);ctx.fillStyle=b%2?'#fffa9f':'#fffddc';ctx.fill()
  }
 }
}
function scenery(z,k){
 const i=G.i;
 for(let a of [-1,1]){
  let v=(k*7+10+a*3)%13,alt=a<0;
  function plant(m,l,d,size){
   let p=point(a*l,d),w=size*p.s*L;
   if(p.x<-.6*w||p.x>W+.6*w)return;
   drawShadow(p.x,p.y,w,.9);sprite(m,p.x,p.y,w,alt)
  }
  if(i===3){
   plant(13,4.4,z+1,3+v*.1);plant(v%2?12:14,2.73,z,1.6+v*.035);plant(13,1.93,z-1,.52);plant(v%3?14:12,2.37,z-2.2,.86);continue
  }
  if(i===4){
   plant(7,4.4,z+1,3.5+.11*v);plant(7,2.5,z,1.5);plant(6,1.89,z-1,.52);continue
  }
  if(i===2&&k%3===0)plant(17,2.49,z,1.36);
  plant(v%2?7:4,4.45+v%3,z+1.7,2.74+v*.086);
  plant(6,3.34,z-.94,1.43);
  if(i===1)plant(8,2.43,z,1.53);
  else plant([4,7,5,4,5,7,8][v%7],2.57,z,1.21+v*.033);
  plant(v%3===0?10:6,1.91,z-.88,.51+(v%5)*.061);
  plant(6,2.28,z-1.9,.86)
 }
}
function object(o,z){
 const p=point(o.x,z),x=p.x,y=p.y,w=p.s*L,t=o.type;
 if(o.collected||z<-3.7)return;
 if(t==='strike'){
  if(!o.locked||o.done)return;
  ctx.save();const a=point(o.x,0),r=point(o.x,35);
  ctx.fillStyle='rgba(255,45,32,'+(.23+.17*sin(18*G.age))+')';
  ctx.beginPath();ctx.moveTo(a.x-L*.46,a.y);ctx.lineTo(r.x-L*r.s*.46,r.y);ctx.lineTo(r.x+L*r.s*.46,r.y);ctx.lineTo(a.x+L*.46,a.y);ctx.fill();
  beam(a.x,a.y,r.x,r.y,L*.018,'#ff9275');
  ctx.fillStyle='#fff4ac';ctx.textAlign='center';ctx.font=U*.35+'px Lilita';ctx.fillText('!',a.x,a.y-U*.99);ctx.restore();return
 }
 if(t==='bell'){
  if(o.done)return;
  const bx=point(G.x,z,1.58),r=w*.23;
  ctx.save();ctx.translate(bx.x,bx.y);ctx.rotate(.23*sin(G.age*6));
  ctx.drawImage(halo,-r*2,-r*2,r*4,r*4);ctx.fillStyle='#4effed';ctx.strokeStyle='#074955';ctx.lineWidth=.12*r;
  ctx.beginPath();ctx.arc(0,-.2*r,r*.65,PI,2*PI);ctx.lineTo(r,.58*r);ctx.lineTo(-r,.58*r);ctx.closePath();ctx.fill();ctx.stroke();
  ctx.fillStyle='#fff7ae';ctx.beginPath();ctx.arc(0,.82*r,r*.22,0,2*PI);ctx.fill();ctx.restore();return
 }
 if(t==='finish'){
  for(let n=-8;n<8;n++)for(let j=0;j<2;j++){ctx.fillStyle=(n+j)%2?'#fff9ca':'#11343d';ctx.fillRect(x+n*w*.2,y-j*.08*w,.203*w,.081*w)}
  for(let a of [-1,1])beam(x+a*1.54*w,y,x+a*1.54*w,y-w*1.73,w*.037,'#582c23');
  ctx.fillStyle='#084951';ctx.fillRect(x-1.56*w,y-1.7*w,w*3.12,w*.4);ctx.fillStyle='#ffec83';ctx.font=w*.27+'px Lilita';ctx.textAlign='center';ctx.fillText('SOUTHWEST MUSHROOMS',x,y-w*1.41,w*2.93);ctx.fillStyle='#fff6dc';ctx.beginPath();ctx.arc(x,y-w*1.97,w*.36,0,2*PI);ctx.fill();ctx.drawImage(imgs['southwest-mushrooms'],x-.34*w,y-2.31*w,w*.68,w*.68);return
 }
 if(t==='rock'){drawShadow(x,y,w);ctx.drawImage(glow,x-w*.64,y-w*1.04,w*1.28,w*1.28);sprite(16,x,y-w*(.05+.05*sin(9*G.age+o.z)),w*.78);return}
 if(t==='heal'){ctx.drawImage(halo,x-.48*w,y-.94*w,w*.96,w*.96);sprite(15,x,y-w*.16,w*.62);return}
 if(t==='crate'){if(o.charged)ctx.drawImage(halo,x-w*.72,y-w*1.18,1.44*w,1.44*w);drawShadow(x,y,w);if(z<0&&o.done&&abs(o.x-G.x)<.5)ctx.globalAlpha*=clamp((z+2.25)/2.25,.01,.65);sprite(3,x,y,w*.82);return}
 const yy=y-w*(.44+sin(G.age*4+o.z)*.045);
 drawShadow(x,y,w*.62,.64);
 if(t==='orb'){ctx.drawImage(orb,x-.36*w,yy-.36*w,.72*w,.72*w);return}
 let match=G.i===t;
 if(match){
  ctx.drawImage(halo,x-w*.61,yy-w*.61,w*1.22,w*1.22);
  ctx.strokeStyle='#fff8a1';ctx.lineWidth=w*.023;ctx.beginPath();ctx.arc(x,yy,w*.39,0,2*PI);ctx.stroke();
  for(let n=0;n<3;n++){let b=G.age*2+n*2.094;ctx.drawImage(glow,x+w*(.39*cos(b)-.145),yy+w*(.39*sin(b)-.145),w*.29,w*.29)}
 }
 sprite(icons[t],x,yy+w*(match?.27:.22),w*(match?.64:.49))
}
function courier(){
 const g=G,p=point(g.x,0),x=p.x,y=p.y-jumpHeight()*U,sz=U*1.02;
 drawShadow(x,p.y,sz*(1-.21*jumpHeight()));
 ctx.save();ctx.translate(x,y-sz*.435);ctx.rotate(g.tilt);
 if(g.rush>0){
  ctx.drawImage(halo,-sz*.88,-sz*.88,sz*1.76,sz*1.76);
  ctx.strokeStyle='#abffff';ctx.lineWidth=sz*.022;ctx.beginPath();ctx.arc(0,0,sz*.52,0,PI*2);ctx.stroke()
 }
 if(g.inv>0&&sin(g.age*18)>0)ctx.globalAlpha=.45;
 if(memory.skin===0&&runner3D){
  try{if(runner3D.draw(ctx,g,sz,quality,state==='start')){ctx.restore();return}}catch{releaseRig()}
 }
 let f=g.jump?24+Math.min(15,floor(g.jump/.86*16)):floor(g.age*(state==='start'?30:55+3*g.i))%24;
 ctx.drawImage(imgs[skins[memory.skin]],(f%8)*320,floor(f/8)*320,320,320,-sz*.5,-sz*.5,sz,sz);ctx.restore()
}
function render(){
 let g=G;wind=sin(g.z*.026)*.74+sin(g.z*.061)*.34;offset=g.x*.16;
 ctx.save();if(g.shake>0)ctx.translate(g.shake*20*sin(g.age*110),0);
 backdrop();environment();
 let batches=[];
 for(let k=Math.max(0,floor(g.z/5)-1);k<=floor(g.z/5)+13;k++){
  let z=k*5-g.z;if(z>=-4)batches.push({z,k})
 }
 for(let o of g.list){let z=o.z-g.z;if(z< -4||z>68||o.collected)continue;batches.push({z,o})}
 if(g.echo)batches.push({z:g.echo.z,echo:true});batches.push({z:0,hero:true});batches.sort((a,b)=>b.z-a.z);
 for(let b of batches){
  ctx.globalAlpha=clamp((68-b.z)/28,.001,1);
  if(b.echo)drawGhost(g);else if(b.hero)courier();else if(b.o)object(b.o,b.z);else{scenery(b.z,b.k);pole(b.z,b.k)}
 }
 ctx.globalAlpha=1;
 for(let p of g.dust){
  let q=point(p.x,p.z,p.y),r=p.r*U*q.s;ctx.fillStyle=p.color;ctx.globalAlpha=Math.min(1,p.life*2.1);
  ctx.beginPath();ctx.arc(q.x,q.y,r,0,PI*2);ctx.fill()
 }
 ctx.globalAlpha=1;
 for(let j=0;j<34;j++){
  let z=(j*11.72+999-g.z*.92)%34,p=point(2.3*sin(j*134.19)-.12*cos(g.age+j),z,1+sin(.8*g.age+j*5.32)),w=L*p.s*.105;
  ctx.drawImage(glow,p.x-w*.5,p.y-w*.5,w,w)
 }
 ctx.drawImage(vignette,0,0);effects();
 if(g.flash>0){ctx.fillStyle='rgba(248,49,16,'+(g.flash*.67)+')';ctx.fillRect(0,0,W,H)}
 ctx.restore();
 $('distance').style.width=100*clamp(g.z/g.len)+'%';$('energy').style.width=(g.rush>0?20*g.rush:10*g.power)+'%';
 $('cue').textContent=g.cueTime>0?g.cue:'';$('tips').style.opacity=state==='start'?1:clamp(4.4-g.age)
}
let last=performance.now(),timer,raf;
// Only run while playing. A short timer backs up throttled animation callbacks in embedded browsers.
function schedule(){
 cancelAnimationFrame(raf);clearTimeout(timer);
 raf=requestAnimationFrame(frame);timer=setTimeout(frame,32)
}
function frame(){
 cancelAnimationFrame(raf);clearTimeout(timer);
 if(state!=='start'&&state!=='run')return;
 const time=performance.now(),dt=clamp((time-last)/1000,.001,.065);last=time;
 if(dt>.034)lag++;else lag=Math.max(0,lag-1);
 if(dt<.021)smooth++;else smooth=Math.max(0,smooth-8);
 if(smooth>240&&quality<1){quality=Math.min(1,quality*1.25);smooth=lag=0;resize()}
 if(lag>=12&&quality>.61&&Math.max(W,H)>880){quality=Math.max(.6,quality*.8);smooth=lag=0;resize()}
 schedule();update(dt);render()
}
function bossPosition(){
 const t=G.age;
 return {x:W*.5+Math.min(W*.245,U*1.17)*sin(t*1.71),y:Y-H*.042+H*.019*cos(t*3.74)}
}
function environment(){
 let t=G.age;
 if(G.i===4){
  const p=bossPosition(),strike=G.anger>0&&G.anger<.29;
  let sz=Math.min(W*.42,H*.29)*(G.harvest>=G.goal?clamp((G.anger+.08)*1.8):1);
  if(sz>1){
   ctx.save();ctx.translate(p.x,p.y);ctx.rotate(.115*sin(t*4));ctx.drawImage(glow,-sz*.86,-sz*.86,sz*1.72,sz*1.72);
   ctx.drawImage(imgs.boss,-sz/2,-sz/2,sz,sz);
   if(strike){ctx.globalCompositeOperation='lighter';ctx.drawImage(glow,-sz*.7,-sz*.75,sz*1.4,sz*1.4)}
   ctx.restore()
  }
  for(let j=0;j<36;j++){
   let r=Math.max(1,L*.007),x=(W+W*((j*.679-t*.23)%1))%W,y=(H*(j*.2756+t*.1))%H;
   beam(x,y,x+r*6,y-r*2,r,'#ffd592ac')
  }
 }
 if(G.i===3){for(let j=0;j<55;j++){
  let x=(.5+.52*sin(81*j+t*.126))*W,y=H*((j*.0832+3-t*.05)%1),r=U*(.02+.011*sin(j+t*4));
  ctx.beginPath();ctx.fillStyle='#90fcffbb';ctx.arc(x,y,r*.42,0,2*PI);ctx.fill()
 }}
}
function effects(){
 const g=G;
 if(g.slam>0){
  const p=point(g.x,0),k=1-g.slam/.38;
  ctx.save();ctx.globalAlpha=1-k;ctx.strokeStyle='#8fffee';ctx.lineWidth=.064*U;
  ctx.beginPath();ctx.ellipse(p.x,p.y,U*(.28+2*k),U*(.1+.56*k),0,0,2*PI);ctx.stroke();ctx.restore()
 }
 if(g.rush>0){
  ctx.save();ctx.globalCompositeOperation='lighter';
  for(let j=0;j<34;j++){
   const a=PI*2*j/34,r=.36+((g.age*2.8+j*.373)%1)*.3;
   beam(W*.5+W*r*cos(a),H*.5+H*r*sin(a),W*.5+W*r*1.2*cos(a),H*.5+H*r*1.2*sin(a),L*.012,'#75fffa77')
  }ctx.restore()
 }
 for(let b of g.bolts){
  const a=point(b.x,0,b.height+.55),dest=bossPosition(),p=t=>[a.x+(dest.x-a.x)*t,a.y+(dest.y-a.y)*t-.17*H*sin(PI*t)];
  const [x,y]=p(b.t),[x0,y0]=p(Math.max(0,b.t-.17));
  beam(x,y,x0,y0,L*.052,'#47e9ff');beam(x,y,x0,y0,L*.023,'white');ctx.drawImage(glow,x-L*.25,y-L*.25,L*.5,L*.5)
 }
 for(let o of g.pops){
  const p=point(o.x,0,o.y),fs=Math.max(W*.019,L*.169);
  ctx.font=fs+'px Lilita';ctx.textAlign='center';ctx.lineWidth=fs*.18;ctx.strokeStyle='#09293d';ctx.fillStyle=o.col;ctx.globalAlpha=clamp(o.life*3);
  let y=p.y-(.66-o.life)*U*.59;ctx.strokeText(o.txt,p.x,y);ctx.fillText(o.txt,p.x,y)
 }
 ctx.globalAlpha=1
}

if(window.location?.hash==='#strike')enterBasin('strike');else if(window.location?.hash==='#wild')enterBasin('wild');else if(window.location?.hash==='#orchard')enterBasin('orchard');
