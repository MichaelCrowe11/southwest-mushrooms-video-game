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
try{Object.assign(memory,JSON.parse(localStorage.getItem('swm-run-1')))}catch{}
for(let i=0;i<5;i++){memory.stars[i]??=0;memory.scores[i]??=0;memory.won[i]??=false;if(memory.won[i])memory.stars[i]=Math.max(memory.stars[i],1)}
const starCount=()=>memory.stars.reduce((n,v)=>n+v,0);
function stars(n){return '<div class="stars" aria-label="'+n+' of 3 stars">'+[1,2,3].map(i=>svg('star',i>n?'dim':'')).join('')+'</div>'}
function save(){try{localStorage.setItem('swm-run-1',JSON.stringify(memory))}catch{}}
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
let audio,bus,beat=0,next=0,storyBeat=0,storyNext=0;
const nativeAudio=window.webkit?.messageHandlers?.gameAudio;
let nativeMode='off',nativeMuted=null;
function audioMode(value){nativeMode=value;nativeAudio?.postMessage({command:'mode',value})}
let nativeAudioStatus=null;
window.sporeNativeAudioStatus=value=>{nativeAudioStatus=value};
function enableAudio(){
 if(nativeAudio){if(nativeMuted!==!!memory.mute){nativeMuted=!!memory.mute;nativeAudio.postMessage({command:'mute',value:nativeMuted})}return}
 const Audio=window.AudioContext||window.webkitAudioContext;
 if((!audio||audio.state==='closed')&&Audio)try{
  audio=new Audio();bus=audio.createGain();bus.connect(audio.destination);
  // Prime the audio graph within the first real user gesture.
  const silent=audio.createBufferSource();silent.buffer=audio.createBuffer(1,1,22050);silent.connect(bus);silent.start();
 }catch{}
 if(audio&&bus){bus.gain.value=memory.mute?0:.48;if(!memory.mute&&audio.state!=='running')audio.resume().catch(()=>{})}
}
document.addEventListener('pointerdown',enableAudio,{capture:true,passive:true});
document.addEventListener('touchend',enableAudio,{capture:true,passive:true});
document.addEventListener('keydown',enableAudio,{capture:true});
function storyMusic(i){
 if(!audio||memory.mute||audio.state!=='running')return;
 storyNext=Math.max(storyNext,audio.currentTime);
 while(storyNext<audio.currentTime+.12){
  const k=storyBeat%16,t=storyNext-audio.currentTime,root=[130.81,146.83,164.81,110,98][i]||130.81;
  const tune=[0,7,12,14,12,7,5,3,0,7,12,15,14,10,7,3];
  if(k%4===0){tone(root,.7,'sine',.13,t);tone(root*1.5,.65,'sine',.07,t)}
  tone(root*2*2**(tune[k]/12),.42,'triangle',.052,t);
  storyBeat++;storyNext+=i===4?.19:.34;
 }
}
function tone(f,d=.15,type='sine',v=.12,delay=0,end=f){
 if(nativeAudio){if(!memory.mute)nativeAudio.postMessage({command:'tone',frequency:f,end,duration:d,kind:type,volume:v,delay});return}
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
const chapters=[
 ['The last golden spore','Shiitake wakes to the sound of a collapsing grove. A shadow has trapped three sprouts. Fight through its guards and save the last survivors before the sanctuary falls.','Rescue the three sprouts.'],
 ['Hold the line','Luna reaches the nursery with the surviving spores. The shadows are closing in, and the nursery is the only shelter for the survivors. Hold the line until the light returns.','Defend the nursery through three waves.'],
 ['The moonlight signal','A signal from Luna breaks through the darkness. She has found the path to the Heart but cannot outrun the shadows alone. Find her and fight a way out together.','Escort Luna through the ambush.'],
 ['Heart of the mycelium','The Sun King has guarded the Heart for generations. Its three corrupted guardians now stand against him. Break their hold and reclaim the power of the network.','Defeat the guardians.'],
 ['Eye of the storm','The Dust Devil rises over the last sanctuary. Shiitake, Luna and the Sun King have brought the light this far. The storm changes its attack as it weakens; fight back and finish it.','Defeat the Dust Devil.']
];
memory.campaign=memory.campaign&&Number.isInteger(memory.campaign.chapter)&&memory.campaign.chapter>=0&&memory.campaign.chapter<=5?memory.campaign:{chapter:0,total:0};
memory.campaign.total=Number.isFinite(memory.campaign.total)&&memory.campaign.total>=0?memory.campaign.total:0;
let campaignActive=false;
function storyMenu(){
 home();
 const c=memory.campaign;
 panel('Story mode','<p>Five chapters. One living world.</p><p class="foot">'+(c.chapter===5?'The network is restored. Replay the adventure.':'Chapter '+(c.chapter+1)+' of 5 · '+chapters[c.chapter][0])+'</p>'+
 button(c.chapter===5?'storynew':'storycontinue',c.chapter===5?'Replay story':c.chapter===0?'Begin story':'Continue story')+
 (c.chapter>0&&c.chapter<5?button('storyreset','New story','plain'):'')+button('home','Back','plain'),'THE MYCELIUM CHRONICLES');
}
// Animated chapter introductions reuse the approved game sprites, not newly generated faces.
function chapterScene(i){
 const scene=['valley','valley','night','cave','storm'][i];
 const cast=[['runner'],['luna'],['runner','luna'],['crown'],['runner','luna','crown']][i];
 return '<div class="chapter-scene" aria-hidden="true" style="--scene:url('+scene+'.webp)"><div class="chapter-sky"></div><div class="chapter-light"></div><div class="chapter-cast">'+cast.map((id,n)=>'<div class="chapter-actor" style="--sprite:url('+id+'.webp);--delay:'+(-n*.19)+'s"></div>').join('')+'</div></div>';
}
function startAdventure(){
 if(memory.campaign.chapter>=5)return storyEnding();
 hidePanel();campaignActive=true;state='adventure';G=null;
 $('home').hidden=$('atlas').hidden=canvas.hidden=$('hud').hidden=$('expand').hidden=true;$('pause').hidden=false;syncTouch();
 storyBeat=0;storyNext=0;enableAudio();audioMode(memory.campaign.chapter===4?'boss':'story');
 SporeAdventure.start(memory.campaign.chapter,{
  tick(i){storyMusic(i)},
  finish(s){audioMode('off');state='adventure-over';$('pause').hidden=true;
   if(s.won){storyCheckpoint({i:s.i,base:memory.campaign.total,score:s.score},true);chime([523,659,784,1047]);haptic('win')}
   else haptic('hit');
   panel(s.won?'Chapter complete':'Try again','<p>'+(s.won?'The network grows stronger. '+fmt(s.score)+' adventure points earned.':'Retry without losing earlier progress.')+'</p>'+button(s.won?'storynext':'storylaunch',s.won?(s.i===4?'Epilogue':'Next chapter'):'Retry chapter')+button('story','Save & exit','plain'),'THE MYCELIUM CHRONICLES');
  },
  error(){audioMode('off');state='error';panel('Adventure unavailable','<p>Some original artwork could not load.</p>'+button('storylaunch','Try again')+button('story','Back','plain'))},
  feedback(ok,kind){if(kind==='dash'){haptic('jump');tone(180,.18,'triangle',.28,0,840)}else if(kind==='attack'){haptic(ok?'hit':'pick');tone(ok?125:220,.18,'triangle',.42,0,55)}else if(ok){haptic('pick');chime([660,880,1175],.055)}else tone(240,.09,'triangle',.10)}
 });
}
function storyChapter(){
 home();campaignActive=true;
 const c=memory.campaign,i=c.chapter;
 if(i>=5)return storyEnding();
 const [name,description]=chapters[i];const objective=SporeAdventure.missions[i].hint;
 panel(name,chapterScene(i)+'<p>'+description+'</p><p class="foot">'+objective+'</p>'+button('storylaunch','Begin chapter')+button('story','Save & exit','plain'),'CHAPTER '+(i+1)+' / 5');
}
function storyEnding(){
 panel('The world lives again',chapterScene(0)+'<p>The last golden spore takes root. Shiitake, Luna and the Sun King watch the desert bloom. The network is whole again.</p><p>'+fmt(memory.campaign.total)+' campaign points</p>'+button('storynew','Replay story')+button('home','Title screen','plain'),'STORY COMPLETE');
}
function storyCheckpoint(g,win){
 if(!campaignActive||!win||g.i!==memory.campaign.chapter)return false;
 memory.campaign={chapter:g.i+1,total:g.base+g.score};save();
 return true;
}
function panel(title,body,tag='',canClose=false){
 const box=$('box');if($('overlay').hidden)focusReturn=document.activeElement;
 $('overlay').hidden=false;syncTouch();box.innerHTML=(canClose?'<button class="close" data-a="close" aria-label="Close">'+svg('x')+'</button>':'')+(tag?'<div class="tag">'+tag+'</div>':'')+'<h2 id="heading">'+title+'</h2>'+body;
 box.scrollTop=0;box.querySelector('.gold,button:last-child')?.focus({preventScroll:true})
}
function hidePanel(){$('overlay').hidden=true;$('box').innerHTML='';syncTouch()}
function home(){
 audioMode('off');if(typeof SporeAdventure!=='undefined')SporeAdventure.stop();campaignActive=false;hidePanel();$('atlas').hidden=true;state='home';$('home').hidden=false;$('hud').hidden=canvas.hidden=$('pause').hidden=true;$('expand').hidden=!full;G=null;syncTouch()
}
let selection=0;
const positions=[[15,67],[31,40],[51,67],[67,35],[88,53]];
function worldMap(i=selection){
 home();state='map';selection=i;$('home').hidden=true;$('atlas').hidden=false;
 const pins=names.map((title,n)=>'<span aria-hidden="true" class="map-marker'+(i===n?' selected':'')+'" style="left:'+positions[n][0]+'%;top:'+positions[n][1]+'%">'+(n+1)+'</span>').join('');
 $('pins').innerHTML=pins;
 $('choices').innerHTML=names.map((title,n)=>'<button type="button" aria-label="'+title+'" aria-pressed="'+(i===n)+'" data-a="pin'+n+'"><span class="route-number">'+(n+1)+'</span><span class="route-label">'+title+'</span></button>').join('');
 $('vista').style.backgroundPosition=matchMedia('(max-aspect-ratio:7/5)').matches?positions[i][0]+'% center':'50% 50%';
 $('tally').innerHTML=svg('star')+starCount()+'/15';
 $('levelname').textContent=names[i];$('target').src=targetFile(i);
 $('objective').textContent=i===4?'Catch 10 gems to stop the Dust Devil.':'Collect '+goals[i]+' × '+sp[i]+'  •  '+(memory.scores[i]?'Best '+fmt(memory.scores[i]):['Easy','Normal','Fast','Expert'][i]);
 $('launch').textContent=i===4?'Face boss':'Start run';$('launch').setAttribute('aria-label',i===4?'Face boss':'Start run')
}
function closet(){
 panel('Outfits','<div class="outfits">'+skins.map((id,n)=>'<button data-a="wear'+n+'" aria-pressed="'+(n===memory.skin)+'"><img alt="" src="'+id+'-icon.webp">'+labels[n]+'<small>'+(memory.skin===n?'Equipped':starCount()<cost[n]?cost[n]+' stars':'Equip')+'</small></button>').join('')+'</div><p id="perk">Earn a star for each goal</p><p class="foot">Fill the order, finish without a hit, and collect three extra targets. Your best rating on each route counts.</p>'+button('close','Done'),starCount()+' of 15 stars',true)
}
window.addEventListener('resize',()=>{if(state==='map'&&$('overlay').hidden)worldMap()});
function pause(){
 if(state==='adventure'||state==='run'||state==='start')audioMode('off');
 if(state==='adventure'){SporeAdventure.pause();origin=state;state='pause';panel('Paused','<p>Progress is saved after each chapter.</p>'+button('resume','Resume')+button('storylaunch','Restart chapter','plain')+button('story','Save & exit','plain'),'STORY MODE');return}
 if(state!=='run'&&state!=='start')return;
 tap=null;origin=state;state='pause';
 panel('Paused','<p>'+sp[G.i]+' &nbsp; '+G.harvest+' / '+G.goal+'</p>'+button('resume','Resume')+button('retry','Restart route','plain')+button(campaignActive?'story':'home',campaignActive?'Save & exit':'Title screen','plain'),names[G.i])
}
function action(a){
 enableAudio();if(a!=='sound')tone(440,.115,'triangle',.19,0,675);
 if(a.startsWith('pin'))return worldMap(+a.slice(-1));
 if(a.startsWith('wear')){
  const n=+a.slice(-1);
  if(starCount()<cost[n]){$('perk').textContent='Earn '+(cost[n]-starCount())+' more stars to unlock '+labels[n]+'.';return}
  memory.skin=n;save();chime([533,799,1056]);closet();return
 }
 switch(a){
 case 'story':storyMenu();break;
 case 'storycontinue':storyChapter();break;
 case 'storyreset':panel('Restart story?','<p>Your arcade records and outfits will be kept. Only the story checkpoint is reset.</p>'+button('storynew','Restart story')+button('story','Cancel','plain'));break;
 case 'storynew':memory.campaign={chapter:0,total:0};save();storyChapter();break;
 case 'storylaunch':if(campaignActive&&memory.campaign.chapter<5)startAdventure();break;
 case 'storynext':storyChapter();break;
 case 'atlas':worldMap();break;
 case 'launch':campaignActive=false;start(selection);break;
 case 'closet':closet();break;
 case 'sound':memory.mute=!memory.mute;save();enableAudio();soundUI();tone(685);break;
 case 'expand':(document.fullscreenElement?document.exitFullscreen():document.documentElement.requestFullscreen()).catch(()=>{});break;
 case 'help':
  panel('How to play','<div class="row">'+badge(0)+'<div>Collect the glowing target. Chain matches for up to 5× points. In the gorge, gems strike the boss.</div></div><div class="row"><img alt="" src="3.webp"><div>Jump crates and fireballs. Jump again in midair for extra height. Winged hearts heal you.</div></div><div class="row">'+svg('orb')+'<div>10 golden spores trigger Spore Rush. Smash crates and pull in every pickup for 5 seconds.</div></div><p>'+(touch()?'Use the arrow buttons and Jump, or swipe to steer and tap the trail to jump.':'Use ← and → or A and D to steer.<br>Space or ↑ jumps. Esc pauses.')+'</p>'+button('play','Play')+'<p class="foot"><a href="privacy.html">Privacy &amp; support</a></p>','',true);break;
 case 'records':
  panel('Records',names.map((n,i)=>'<div class="row">'+badge(i)+'<div>'+n+stars(memory.stars[i])+'<span class="foot">'+(memory.won[i]?'Complete':'Open')+'</span></div><strong>'+fmt(memory.scores[i])+'</strong></div>').join('')+'<p>Best total &nbsp; '+fmt(memory.best)+'</p>'+button('close','Back'),' ',true);break;
 case 'close':hidePanel();focusReturn?.focus();break;
 case 'play':campaignActive=false;start(memory.won.every(Boolean)?0:memory.won.indexOf(false));break;
 case 'pause':pause();break;
 case 'resume':hidePanel();state=origin;syncTouch();if(state==='adventure'){audioMode(memory.campaign.chapter===4?'boss':'story');SporeAdventure.resume();break}audioMode(G?.i===4?'boss':'arcade');last=performance.now();schedule();break;
 case 'retry':start(G.i,G.base);break;
 case 'next':start(G.i+1,G.base+G.score);break;
 case 'again':start(0);break;
 case 'reload':location.reload();break;
 case 'home':home();break
 }
}
// WKWebView can drop the synthesized click on the first tap after launch.
// Accept a completed primary touch inside the map button. Keep keyboard,
// VoiceOver and mouse activation on the normal click path.
$('home').addEventListener('pointerup',e=>{
 if(e.pointerType!=='touch'||!e.isPrimary||state!=='home'||!$('overlay').hidden)return;
 const button=e.target.closest('button[data-a="atlas"]');
 if(!button)return;
 const rect=button.getBoundingClientRect();
 if(e.clientX>=rect.left&&e.clientX<=rect.right&&e.clientY>=rect.top&&e.clientY<=rect.bottom){
  action('atlas');
 }
});
document.addEventListener('click',e=>{let b=e.target.closest('button');if(b?.dataset.a==='atlas'&&state==='map')return;if(b&&(!$('overlay').hidden&&!b.closest('#box')))return;if(b?.dataset.a)action(b.dataset.a)});
document.addEventListener('visibilitychange',()=>{if(document.hidden){pause();audio?.suspend().catch(()=>{})}});
window.addEventListener('blur',pause);
function makeCourse(i){
 const list=[],add=(z,x,type)=>list.push({z,x,type});
 const space=[14,13,12.6,13.4,14.8][i],n=[24,32,40,44,44][i];let lane=0,prev=0;
 for(let k=0;k<n;k++){
  let z=24+k*space;
  const barrier=k%8===5||i>=2&&k%8===3;
  if(k===11&&i<2||k===17||k===33){add(z,(lane+1)%3-1,'heal');continue}
  if(i===4&&k%4===0&&k>0){
   lane=lane===0?(Math.random()<.5?-1:1):0;
   for(let a=-1;a<=1;a++)add(z,a,a===lane?i:'rock');
   continue
  }
  if(barrier){for(let j=-1;j<=1;j++)add(z,j,i===4?'rock':'crate');list.at(-1).wall=true;continue}
  prev=lane;lane=k<2?0:k===2?-1:k===4?1:clamp(lane+(Math.random()<.5?-1:1),-1,1);
  if(k%2===0){
   add(z,lane,i);
   if(k>2) add(z,lane===0?(Math.random()<.5?-1:1):0,i===4?'rock':(i+1+floor(Math.random()*2))%4)
  }else{
   lane=prev;
   for(let j=-1;j<=1;j++)if(j!==lane&&(k===3||i>=2||Math.random()<.52)&&k!==1)add(z,j,i===4?'rock':'crate');
   for(let d=-1;d<=1;d++)add(z+d*3.3,lane,'orb')
  }
 }
 add(24+n*space,0,'finish');return list
}
async function start(i,base=0){
 if(state==='load')return;state='load';hidePanel();
 panel('Getting ready','<p>Loading the trail…</p>');
 try{await loadRoute(i)}catch{state='error';panel('Trail unavailable','<p>Some game art could not load.</p>'+button(campaignActive?'storylaunch':'launch','Try again')+button('home','Title screen','plain'));selection=i;return}
 hidePanel();tap=null;enableAudio();audioMode(i===4?'boss':'arcade');
 let list=makeCourse(i);selection=i;$('atlas').hidden=true;
 G={i,base,list,len:list.at(-1).z,goal:goals[i],score:0,chain:0,hits:0,air:false,launchHeight:0,bolts:[],pops:[],anger:0,harvest:0,hp:3,z:0,x:0,lane:0,tilt:0,jump:0,inv:0,flash:0,power:0,rush:0,age:0,speed:[10.8,12.6,14.5,15.8,16.8][i],dust:[],cue:'',cueTime:0,shake:0,tick:-1,trail:0};
 $('home').hidden=$('expand').hidden=true;canvas.hidden=$('hud').hidden=$('pause').hidden=false;
 $('specimen').src=targetFile(i);$('species').textContent=sp[i];
 $('tips').textContent=touch()?'Swipe or use the buttons':'←  →   Steer      •      Space   Jump';
 if(i===4)$('tips').textContent='Catch the gems  •  Jump the fireballs';state='start';syncTouch();resize();hud();beat=0;next=0;last=performance.now();schedule()
}
function hud(){
 $('combo').hidden=G.chain<2;$('combo').textContent=Math.min(5,G.chain)+'× combo';
 $('hearts').innerHTML=[0,1,2].map(n=>svg('heart',n>=G.hp?'lost':'')).join('');
 $('score').textContent=fmt(G.score+G.base);$('quota').textContent=G.harvest+' / '+G.goal+(G.harvest>=G.goal?' ✓':'');
 $('power').textContent=G.rush>0?'RUSH':G.power+'/10';
}
function finish(win){
 audioMode('off');state='over';const g=G,old=memory.best;
 const prior=starCount(),rating=win?1+Number(g.hits===0)+Number(g.harvest>=g.goal+3):0;
 if(win){g.score+=g.hp*150;memory.won[g.i]=true;memory.stars[g.i]=Math.max(memory.stars[g.i],rating)}
 let unlocked=cost.findIndex(c=>prior<c&&starCount()>=c);haptic(win?'win':'hit');
 memory.scores[g.i]=Math.max(memory.scores[g.i],g.score);memory.best=Math.max(old,g.score+g.base);save();
 const advanced=storyCheckpoint(g,win);
 chime(win?[523,659,784,1047,1318]:[392,330,247,196],.12);
 panel(win?(g.i===4?'Storm cleared!':'Order filled!'):g.hp===0?'Out of hearts':'Short harvest',
 (win?stars(rating):'')+(unlocked>0?'<p class="yellow">New outfit unlocked · '+labels[unlocked]+'</p>':'')+'<div class="result">'+badge(g.i)+g.harvest+' / '+g.goal+'</div><p>'+sp[g.i]+' &nbsp; • &nbsp; '+fmt(g.score+g.base)+' points</p>'+
 (win?'<p class="foot">+'+g.hp*150+' heart bonus'+(g.score+g.base>old?' &nbsp; • &nbsp; New best!':'')+'</p>':'<p class="foot">'+(g.hp===0?'Jump over a full row of crates.':'Follow the glowing rings to fill the order.')+'</p>')+
 (advanced?button('storynext',g.i===4?'Epilogue':'Next chapter'):win?g.i<4?button('next',names[g.i+1]):button('again','Run again'):button('retry','Try again'))+(campaignActive?button('story','Save & exit','plain'):button('atlas','World map','plain')),names[g.i])
}
function steer(d){
 if(state!=='run'&&state!=='start')return;
 if(d){G.lane=clamp(G.lane+d,-1,1);tone(210,.12,'sine',.085,0,340)}
 else if(state==='start'&&G.age>1.88){G.bufferJump=true}
 else if(state==='run'&&(!G.jump||!G.air&&G.jump>.11)){
  G.air=G.jump>0;G.launchHeight=jumpHeight();G.jump=.001;
  if(G.air)burst(G.x,'#adfff9',15,G.launchHeight);
  haptic('jump');tone(G.air?490:240,.24,'triangle',.2,0,G.air?1260:830)
 }
}
document.addEventListener('keydown',e=>{
 if(e.altKey||e.ctrlKey||e.metaKey)return;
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
 if(state==='home'){if((k==='enter'||k===' ')&&!e.repeat&&document.activeElement.tagName!=='BUTTON'){e.preventDefault();action('play')}return}
 if(state==='adventure'){if(k==='escape'||k==='p')pause();return}
 if(e.repeat)return;
 if(k==='escape'||k==='p'){action('pause');return}
 let d={arrowleft:-1,a:-1,arrowright:1,d:1,' ':0,arrowup:0,w:0}[k];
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
 if(Math.max(abs(x),abs(y))>22){if(abs(x)>abs(y))steer(Math.sign(x));else if(y<0)steer(0);tap=null}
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
function update(dt){
 let g=G;g.age+=dt;const dx=clamp(g.lane-g.x,-dt*6.9,dt*6.9);g.x+=dx;g.tilt+=(dx/dt*.031-g.tilt)*Math.min(1,dt*11);
 if(state==='start'){
  const k=floor(g.age/.72);
  if(k!==g.tick){g.tick=k;tone(k<3?475:940,.19,'triangle',.24);cue(k===0?names[g.i]:k<3?String(3-k):'GO!',.62)}
  if(k>=3){state='run';g.age=0;if(g.bufferJump)steer(0)}return
 }
 music();g.anger-=dt;
 for(let shot of g.bolts)shot.t+=dt*2.5;
 g.bolts=g.bolts.filter(shot=>shot.t<1);
 for(let p of g.pops)p.life-=dt;
 g.pops=g.pops.filter(p=>p.life>0);
 g.cueTime-=dt;g.inv-=dt;g.flash-=dt;g.shake-=dt;
 if(g.rush>0){g.rush-=dt;if(g.rush<=0){for(let o of g.list)if(danger(o)&&!o.done&&o.z-g.z<g.speed*.78)o.charged=true;hud()}}
 const wall=g.list.find(o=>o.wall&&!o.charged&&!o.done&&o.z>g.z);
 if(wall&&wall.z-g.z<g.speed*.72&&g.rush<=0&&g.inv<=0&&!g.jump)cue('JUMP!',.15);
 g.z+=dt*g.speed*(1+.1*g.z/g.len);
 if(g.jump>0){g.jump+=dt;if(g.jump>=.86){g.jump=0;g.air=false;burst(g.x,'#ffe7a0',9,.04)}}
 g.trail+=dt;
 if(g.trail>.036){g.trail=0;if(!g.jump||g.rush>0)burst(g.x+(Math.random()-.5)*.24,g.rush>0?'#7efff2':'#ffdfa6',1,jumpHeight()+.02)}
 for(let p of g.dust){p.life-=dt;p.x+=p.vx*dt;p.y+=p.vy*dt;p.vy-=dt*5;p.z+=(p.vz-5)*dt}
 g.dust=g.dust.filter(p=>p.life>0&&p.y>0);
 for(const o of g.list){
  if(o.done)continue;
  let dz=o.z-g.z;if(dz>2.6)break;
  if(o.type==='finish')continue;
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
   if(g.harvest===g.goal){cue(g.i===4?'Storm cleared!':'Order filled!',1.1);chime([659,880,1108,1320])}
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
// The engine branch defaults to the GPU prototype; ?renderer=canvas restores the original path.
let terrainGPU,terrainAttempted=false;
let rendererBackend='canvas';
function gpuTerrain(sand,night){
 if(!terrainAttempted){
  terrainAttempted=true;
  if(typeof SporeTerrainGPU!=='undefined'&&!/[?&]renderer=canvas(?:&|$)/.test(window.location?.search||''))terrainGPU=SporeTerrainGPU.create();
 }
 return terrainGPU?.draw(sand,{width:W,height:H,horizon:Y,focal:F,lane:L,offset,distance:G.z,wind,night});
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
 const accelerated=gpuTerrain(sand,night);
 rendererBackend=accelerated?'webgl2':'canvas';
 if(accelerated)ctx.drawImage(accelerated,0,0);
 else {
 let step=Math.max(1,round(H/(quality<.85?235:360)));
 for(let y=Math.floor(begin);y<H+step;y+=step){
  const scale=(y-Y)/F,z=11/scale-11,span=6*scale*L;
  let x=W/2+(bend(z)-offset)*scale*L,sy=1023-((G.z+z+30)*256%1024);
  let dh=clamp(11*step*256/(F*scale*scale),1,70);
  ctx.drawImage(sand,0,Math.min(1024-dh,sy),3072,dh,x-span/2,y,span,step+.3)
 }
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
 if(t==='finish'){
  for(let n=-8;n<8;n++)for(let j=0;j<2;j++){ctx.fillStyle=(n+j)%2?'#fff9ca':'#11343d';ctx.fillRect(x+n*w*.2,y-j*.08*w,.203*w,.081*w)}
  for(let a of [-1,1])beam(x+a*1.54*w,y,x+a*1.54*w,y-w*1.73,w*.037,'#582c23');
  ctx.fillStyle='#084951';ctx.fillRect(x-1.56*w,y-1.7*w,w*3.12,w*.4);ctx.fillStyle='#ffec83';ctx.font=w*.27+'px Lilita';ctx.textAlign='center';ctx.fillText('SPORE RUN',x,y-w*1.41,w*2.93);ctx.fillStyle='#fff6dc';ctx.beginPath();ctx.arc(x,y-w*1.97,w*.36,0,2*PI);ctx.fill();ctx.drawImage(imgs['southwest-mushrooms'],x-.34*w,y-2.31*w,w*.68,w*.68);return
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
 batches.push({z:0,hero:true});batches.sort((a,b)=>b.z-a.z);
 for(let b of batches){
  ctx.globalAlpha=clamp((68-b.z)/28,.001,1);
  if(b.hero)courier();else if(b.o)object(b.o,b.z);else{scenery(b.z,b.k);pole(b.z,b.k)}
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

if(typeof SporeAdventure!=='undefined')SporeAdventure.bind();
// Read-only diagnostics enabled only on the browser QA URL. No user data is exported.
if(/[?&]qa=1(?:&|$)/.test(window.location?.search||'')){
 Object.defineProperty(window,'sporeRunQA',{value:Object.freeze({snapshot:()=>({state,backend:rendererBackend,route:G?.i,position:G?.z,chapter:memory.campaign.chapter,quality,canvas:[canvas.width,canvas.height],adventure:typeof SporeAdventure!=='undefined'?SporeAdventure.snapshot():null,audioState:nativeAudio?'native':audio?.state||'not-started',nativeAudioStatus,muted:!!memory.mute})})});
}
