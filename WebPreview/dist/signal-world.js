import {display} from './phone-gpu.js?v=18b';
import {Strike,contact,reach,power} from './strike.js?v=18';
import {effects,moves,poseOf,strikeSound} from './impact.js?v=18';
import {wildlife,sites} from './wild.js?v=18b';
import {bellOrchard,orchard} from './orchard.js?v=12';
import {guardians} from './guardians.js';
import {portraitLens} from './portrait.js';
import {borders,footfalls} from './sunrise.js?v=14';
import {courier} from './courier.js?v=18';
import {chapters,endings,mission,targetOf,step,distance,sidestep} from './signal-duel.js?v=3';
import * as T from './vendor/three.module.min.js';
import {echoes,relay,start,nearby,interact,createQuest,resolve,hasChapterFilm,grantChapterFilm} from './understory-quest.js';
import {sampleSequence} from './understory-cinema.js';
const $=id=>document.getElementById(id), W=$('world'), touchUI=matchMedia('(pointer:coarse)').matches||innerWidth<780;
const reduced=matchMedia('(prefers-reduced-motion:reduce)').matches;
const v=(x,y,z)=>new T.Vector3(x,y,z),clamp=(n,a,b)=>Math.min(b,Math.max(a,n));
const storeKey='trial-understory-chapter-01';
let gpu;
try{gpu=new T.WebGLRenderer({canvas:W,antialias:true,powerPreference:'high-performance'});}
catch{$('headline').textContent='3D unavailable';$('body').textContent='This browser could not start WebGL. Try opening Spore Run directly in Safari, or return to the Arcade.';$('start').hidden=true}
function exitMode(message='home'){
 if(window.parent!==window)window.parent.postMessage(message,location.origin);else location.href='./'
}
document.querySelectorAll('a[href="index.html"]').forEach(a=>a.onclick=e=>{e.preventDefault();exitMode()});
W.addEventListener('webglcontextlost',e=>{
 e.preventDefault();exitMode('graphicsLost')
});
if(gpu)init(gpu);else exitMode('ready');
function init(render){
 let seed=17;const rand=()=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296};
 const S=new T.Scene();S.fog=new T.FogExp2(0xffc9a2,.022);
 const cam=new T.PerspectiveCamera(58,1,.09,140);cam.position.set(5,4,21);
 render.toneMapping=T.ACESFilmicToneMapping;render.toneMappingExposure=1.09;
 render.shadowMap.type=T.PCFSoftShadowMap;
 const hemi=new T.HemisphereLight(0xfff5ed,0xbc8173,1.55);S.add(hemi);
 const sun=new T.DirectionalLight(0xffc37c,3.27);sun.position.set(-32,39,-28);const gpuBudget=display(render,sun);
 const sh=sun.shadow;sh.mapSize.set(1024,1024);sh.camera.left=sh.camera.bottom=-10;sh.camera.right=sh.camera.top=10;sh.normalBias=.027;sh.bias=-.0003;S.add(sun,sun.target);
 const fill=new T.DirectionalLight(0xadcdff,.97);fill.position.set(19,9,24);S.add(fill);
 const paintedSky=new T.TextureLoader().load('valley.webp');paintedSky.colorSpace=T.SRGBColorSpace;
 const sky=new T.Mesh(new T.SphereGeometry(104,32,16),new T.ShaderMaterial({side:T.BackSide,depthWrite:false,uniforms:{plate:{value:paintedSky},grade:{value:1}},
 vertexShader:'varying vec3 s;void main(){s=normalize(position);gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}',
 fragmentShader:`uniform sampler2D plate;uniform float grade;varying vec3 s;
 void main(){
  vec3 d=normalize(s);
  float theta=atan(d.x,-d.z)+.69;
  float x=acos(cos(theta+1.5707963))/3.1415926;
  float y=.447+d.y*1.64;
  vec3 art=pow(texture2D(plate,vec2(x,clamp(y,.06,.993))).rgb,vec3(.454545));
  art=mix(art,vec3(.04,.37,.65),smoothstep(.88,1.46,y));
  float sunDist=length(d-normalize(vec3(.50,.255,-.825)));
  art+=vec3(1.,.59,.22)*(.41*exp(-sunDist*3.8)+.83*exp(-sunDist*16.)+1.25*(1.-smoothstep(.048,.057,sunDist)));
  gl_FragColor=vec4(art*grade,1.);
 }` }));
 sky.renderOrder=-100;S.add(sky);
 const mat=(color,r=.85,metalness=0,extra={})=>new T.MeshStandardMaterial({color,roughness:r,metalness,...extra});
 const loader=new T.TextureLoader();
 function tex(name,repeat=1,color=true){
   const t=loader.load('materials/'+name+'.webp');t.colorSpace=color?T.SRGBColorSpace:T.NoColorSpace;
   t.wrapS=t.wrapT=T.RepeatWrapping;t.repeat.setScalar(repeat);t.anisotropy=Math.min(8,render.capabilities.getMaxAnisotropy());return t
 }
 const stratum=tex('strata-albedo'),strataBump=tex('strata-relief',1,false),silt=tex('silt-albedo',43),siltBump=tex('silt-relief',43,false);
 const cloth=tex('woven-cloth',3),gills=tex('oyster-gills'),halo=tex('glow',1,false);
 const gillMaterial=mat(0xffdbb2,.91,0,{map:gills});
 const rockDetail={map:stratum,bumpMap:strataBump,bumpScale:.24};
 function lightHalo(col,x,y,z,size,opacity=.31,parent=S){
   const f=new T.Sprite(new T.SpriteMaterial({alphaMap:halo,fog:false,color:col,transparent:true,opacity,depthWrite:false,blending:T.AdditiveBlending}));
   f.position.set(x,y,z);f.scale.set(size,size,1);parent.add(f);return f
 }
 const geo={rock:new T.IcosahedronGeometry(1,2),ball:new T.SphereGeometry(1,16,10),box:new T.BoxGeometry(),stem:new T.CylinderGeometry(.68,1,1,9),ring:new T.TorusGeometry(1,.04,8,48),cap:new T.SphereGeometry(1,22,13,0,Math.PI*2,0,Math.PI*.57)};
 function mesh(g,m,x,y,z,sx=1,sy=sx,sz=sx,parent=S,cast=false){const o=new T.Mesh(g,m);o.position.set(x,y,z);o.scale.set(sx,sy,sz);o.castShadow=o.receiveShadow=cast;parent.add(o);return o}
 function point(col,x,y,z,power=22,distance=8){const o=new T.PointLight(col,power,distance,2);o.position.set(x,y,z);S.add(o);return o}
 function height(x,z){return .27*Math.sin(x*.27)+.25*Math.sin(z*.31)+.15*Math.sin((x-z)*.61)+.1*Math.cos(x*.68+z*.27)}
 const land=new T.PlaneGeometry(120,120,108,108);land.rotateX(-Math.PI/2);const tp=land.attributes.position,tc=[];
 for(let i=0;i<tp.count;i++){const x=tp.getX(i),z=tp.getZ(i),y=height(x,z);tp.setY(i,y);const w=new T.Color().setHSL(.064+rand()*.016,.57+rand()*.16,.34+y*.068+rand()*.081);tc.push(w.r,w.g,w.b)}
 land.setAttribute('color',new T.Float32BufferAttribute(tc,3));land.computeVertexNormals();
 const ground=mesh(land,new T.MeshStandardMaterial({vertexColors:true,roughness:.97,map:silt,bumpMap:siltBump,bumpScale:.045}),0,0,0);ground.receiveShadow=true;
 // Break up the tiled soil with a second albedo sample at a different scale.
 ground.material.onBeforeCompile=shader=>{
  shader.fragmentShader=shader.fragmentShader.replace('#include <map_fragment>',`
   #include <map_fragment>
   vec2 st2=mat2(.79,-.61,.61,.79)*vMapUv*.173;
   vec3 clay=texture2D(map,st2).rgb;
   diffuseColor.rgb*=mix(vec3(.65,.58,.62),vec3(1.21,1.12,1.),smoothstep(.1,.76,clay.r));
  `)
 };
 const rocks=[0xb08868,0x936455,0xc08d68,0x566661,0x674f56].map(c=>mat(c,.86,0,rockDetail));const sand=mat(0xb49370,.9,0,rockDetail),ivory=mat(0xf6d7a8),lichen=mat(0x5b8773);
 for(let i=0;i<67;i++){const a=i/67*6.283,r=31+rand()*16,x=Math.cos(a)*r,z=Math.sin(a)*r-5,h=1+rand()*3;const o=mesh(geo.rock,rocks[i%5],x,h*.34,z,2.2+rand()*4,h,2.8+rand()*4);o.rotation.set(rand()*.25,rand()*6.3,rand()*.24-.14);
 if(i%2===0)mesh(geo.rock,rocks[(i+2)%5],x+.4,h*.85,z,1.3+rand()*2,1.1,2+rand()*2);}
 for(let i=0;i<92;i++){const x=rand()*55-27,z=rand()*55-35,q=.1+rand()*.72;if(Math.hypot(x,z-12)<3||Math.abs(x-relay.x)<3&&Math.abs(z-relay.z)<3)continue;mesh(geo.rock,rocks[i%5],x,height(x,z)-q*.04,z,q*1.8,q*.63,q).rotation.set(rand(),rand()*7,rand())}
 const dummy=new T.Object3D();
 const path=[[start.x,start.z]];
 for(const [i,p] of echoes.entries())path.push([p.x,p.z],...(chapters[i].trail||[]));
 path.push([relay.x,relay.z]);
 const footsteps=footfalls(S,halo);
 const paint=borders(S,loader,height,rand,[path],halo);
 function patio(x,z,r){const p=mesh(new T.CylinderGeometry(r,r*1.025,.24,28),rocks[4],x,height(x,z)+.045,z,1,1,1,S,true);return p.position.y+.12}
 const house=new T.Group();house.position.set(-14,height(-14,16),16.6);S.add(house);
 const shed=mat(0x686862,.62,.24,rockDetail), ironwork=mat(0x52636c,.53,.55,rockDetail);
 mesh(geo.box,shed,0,1.22,0,5.6,2.44,3.7,house);
 const leftRoof=mesh(geo.box,ironwork,-1.43,2.68,0,3.13,.19,4.25,house),rightRoof=mesh(geo.box,ironwork,1.43,2.68,0,3.13,.19,4.25,house);
 leftRoof.rotation.z=.22;rightRoof.rotation.z=-.22;
 for(let n=0;n<30;n++){const x=n*.182-2.64;mesh(geo.box,n%4===0?ironwork:shed,x,1.2,-1.871,.042,2.32,.06,house)}
 const windows=new T.MeshStandardMaterial({color:0xf6ce9a,emissive:0xffa246,emissiveIntensity:1.45});
 for(let x of [-1.62,-.5,.62]){mesh(geo.box,ironwork,x,1.51,-1.91,.98,1.04,.09,house);mesh(geo.box,windows,x,1.51,-1.965,.81,.79,.025,house);mesh(geo.box,ironwork,x,1.51,-1.984,.052,.9,.02,house)}
 mesh(geo.box,rocks[4],1.93,.98,-1.92,1.02,1.94,.11,house);
 mesh(geo.ball,mat(0xdbad64,.32,.8),2.27,.91,-1.988,.076,.076,.076,house);
 const lamp=point(0xff9e51,-14,1.83,14.16,17,12);
 lightHalo(0xffb679,0,1.62,-2.02,5,.24,house);
 const pipeY=height(-9.3,12.95),pipe=mat(0x855e4e,.52,.44,rockDetail),valveMat=mat(0xa3553a,.62,.43,{map:stratum});
 const inlet=mesh(geo.stem,pipe,-9.3,pipeY+.19,12.95,.15,3.6,.15);inlet.rotation.x=Math.PI/2;
 mesh(geo.stem,pipe,-9.3,pipeY+.46,12.8,.14,.54,.14);
 const valve=mesh(geo.ring,valveMat,-9.3,pipeY+.78,12.8,.36,.36,.36);valve.rotation.x=-Math.PI/2;
 for(let i=0;i<3;i++){let q=mesh(geo.box,valveMat,-9.3,pipeY+.78,12.8,.68,.05,.043);q.rotation.y=i*Math.PI/3}
 for(let i=0;i<9;i++)mesh(geo.rock,rocks[i%5],-10+(i%3)*.6,height(-10,12)+.06,14-i*.49,.24,.097,.29);
 for(let i=0;i<9;i++)mesh(geo.rock,sand,Math.sin(i)*.25,height(0,11-i*.8)+.025,11-i*.8,.35,.06,.21);
 const gy=patio(relay.x,relay.z,3.4),gate=new T.Group();gate.position.set(relay.x,gy,relay.z);S.add(gate);
 const seam=new T.MeshStandardMaterial({color:0x78ecd3,emissive:0x58eed0,emissiveIntensity:.42,roughness:.48,metalness:.16});
 mesh(new T.TorusGeometry(2.18,.21,10,62,Math.PI),mat(0x625751,.65,.46),0,.23,0,1,1,1,gate,true);
 mesh(new T.TorusGeometry(2.17,.046,8,62,Math.PI),seam,0,.23,.24,1,1,1,gate);
 for(let i=0;i<17;i++){const a=i/16*Math.PI;const o=mesh(geo.box,rocks[i%4],2.44*Math.cos(a),.26+2.44*Math.sin(a),-.015,.54,.4,.56,gate);o.rotation.z=a-Math.PI/2}
 const vault=mesh(geo.ball,seam,0,1.08,.15,.41,.41,.41,gate);
 const relayHalo=lightHalo(0x8effcf,0,1.08,.41,2.6,.27,gate);
 const relayInlay=mat(0x96795b,.57,.47,{map:stratum,bumpMap:strataBump,bumpScale:.06});
 for(let k=0;k<26;k++){const a=k/26*Math.PI*2,f=mesh(geo.box,relayInlay,Math.cos(a)*2.9,.143,Math.sin(a)*2.9,.022,.016,k%5===0?.36:.19,gate);f.rotation.y=-a+Math.PI/2}
 const relayRim=mesh(geo.ring,relayInlay,0,.149,0,2.93,2.93,2.93,gate);relayRim.rotation.x=-Math.PI/2;
 const gateLight=point(0x79ffcb,relay.x,gy+1.65,relay.z+1,7,11);
 const caps=[0xc67d54,0x88b9ad,0xbeb4e4,0xe9a959].map(c=>mat(c,.55,0,{map:stratum,bumpMap:strataBump,bumpScale:.033}));
 function mushroom(x,y,z,s,cap,parent=S){const g=new T.Group();g.position.set(x,y,z);parent.add(g);mesh(geo.stem,ivory,0,s*.42,0,s*.14,s*.84,s*.14,g);mesh(geo.cap,cap,0,s*.83,0,s*.85,s*.34,s*.85,g);mesh(geo.ball,ivory,0,s*.8,0,s*.78,s*.062,s*.78,g);mesh(new T.CircleGeometry(s*.76,26),gillMaterial,0,s*.738,0,1,1,1,g).rotation.x=Math.PI/2;return g}
 const beacons=echoes.map((e,n)=>{
  const y=patio(e.x,e.z,1.6),grp=new T.Group();grp.position.set(e.x,y,e.z);S.add(grp);
  const lum=new T.MeshStandardMaterial({color:e.color,emissive:e.color,emissiveIntensity:1.35,roughness:.34});
  for(let i=0;i<6;i++){let a=i*Math.PI/3;mesh(geo.rock,rocks[n],Math.cos(a)*1.08,.12,Math.sin(a)*1.08,.44,.37,.45,grp);mushroom(Math.cos(a)*1.32,.04,Math.sin(a)*1.32,.4+rand()*.4,caps[(i+n)%4],grp)}
  const gem=mesh(new T.OctahedronGeometry(.46),lum,0,1.38,0,1,1.26,1,grp);
  const beam=mesh(new T.CylinderGeometry(.045,.25,12,16,1,true),new T.MeshBasicMaterial({color:e.color,transparent:true,opacity:.27,side:T.DoubleSide,depthWrite:false,blending:T.AdditiveBlending}),0,6.4,0,1,1,1,grp);
  const r=mesh(geo.ring,lum,0,.3,0,.66,.66,.66,grp);r.rotation.x=-Math.PI/2;const bloom=lightHalo(e.color,0,1.39,.12,2.35,.42,grp);return {gem,beam,r,bloom,lamp:point(e.color,e.x,y+2,e.z,8)}
 });
 const underground=new T.Group();underground.position.y=-64;S.add(underground);underground.visible=false;
const cavePainting=loader.load('cave.webp');cavePainting.colorSpace=T.SRGBColorSpace;
 const caveBackdrop=mesh(new T.PlaneGeometry(47,24),new T.MeshBasicMaterial({map:cavePainting,color:0x8cc8c9,depthWrite:true,toneMapped:false}),0,8.9,-15.8,1,1,1,underground);
 const caveRock=mat(0x394958,.78,0,rockDetail), glow=new T.MeshStandardMaterial({color:0x87f9dc,emissive:0x257e72,emissiveIntensity:1.45,roughness:.43});
 mesh(new T.CircleGeometry(38,40),caveRock,0,0,0,1,1,1,underground).rotation.x=-Math.PI/2;
 for(let i=0;i<38;i++){let a=rand()*6.283,r=10+rand()*25,h=5+rand()*14;mesh(geo.rock,caveRock,Math.cos(a)*r,h*.53,Math.sin(a)*r,2+rand()*3,h,3+rand()*3,underground)}
 for(let i=0;i<53;i++){let a=i*2.4,r=2+rand()*16;const p=new T.CatmullRomCurve3([v(0,.14,0),v(Math.cos(a+.25)*r*.36,.1+rand()*.52,Math.sin(a+.25)*r*.36),v(Math.cos(a)*r*.69,.2,Math.sin(a)*r*.69),v(Math.cos(a-.2)*r,.12,Math.sin(a-.2)*r)]);mesh(new T.TubeGeometry(p,27,.008+rand()*.019,5,false),glow,0,0,0,1,1,1,underground)}
 const harvestArt=[0,1,2,9].map(i=>{const m=loader.load(i+'.webp');m.colorSpace=T.SRGBColorSpace;return new T.SpriteMaterial({map:m,alphaTest:.15,transparent:true,color:0xb9eed9,toneMapped:false});});
 for(let i=0;i<31;i++){let a=rand()*6.28,r=2.7+rand()*14,x=Math.cos(a)*r,z=Math.sin(a)*r,sz=.68+rand()*1.65;if(x>-.7&&x<8&&z>2.5&&z<12)continue;const b=new T.Sprite(harvestArt[i%4]);b.scale.set(sz,sz,1);b.position.set(x,sz*.46,z);underground.add(b);}
 for(let i=0;i<12;i++){let a=rand()*6.28,r=3.6+rand()*14,x=Math.cos(a)*r,z=Math.sin(a)*r;if(x>-1&&x<8&&z>1&&z<12)continue;mushroom(x,0,z,.45+rand()*1.1,caps[i%4],underground)}
 const network=new T.Group();network.position.y=1.29;underground.add(network);
 const ivoryCore=new T.MeshStandardMaterial({color:0xf5daba,emissive:0xdba763,emissiveIntensity:1.15,roughness:.42,map:stratum,bumpMap:strataBump,bumpScale:.095});
 const podShell=new T.MeshStandardMaterial({color:0x95f5d8,emissive:0x74dcae,emissiveIntensity:.34,transparent:true,opacity:.35,roughness:.23,depthWrite:false});
 mesh(geo.ball,ivoryCore,0,.19,0,.78,1.04,.72,network);
 mesh(geo.ball,podShell,0,.21,0,.89,1.16,.8,network);
 for(let i=0;i<7;i++){const a=i/7*6.28,q=mesh(geo.ball,ivoryCore,Math.cos(a)*.61,-.21+i%2*.29,Math.sin(a)*.63,.33,.48,.27,network);q.rotation.z=Math.cos(a)*.48;}
 const nodeGlow=lightHalo(0x8fffcd,0,1.92,.1,7.6,.38,underground);
 const orbit=mesh(geo.ring,glow,0,.09,0,1.07,1.07,1.07,underground);orbit.rotation.x=Math.PI/2;
 const undergroundLights=[point(0x6affc9,1,-59,3,106,23),point(0x9687ff,-5,-59,-4,110,22)];undergroundLights.forEach(o=>o.visible=false);
 const sp=new Float32Array(700*3);for(let i=0;i<sp.length;i+=3){sp[i]=rand()*63-31;sp[i+1]=rand()*8.2+.3;sp[i+2]=rand()*62-42}const pg=new T.BufferGeometry();pg.setAttribute('position',new T.BufferAttribute(sp,3));
 const drift={value:0},scalePx={value:640};
 const dust=new T.Points(pg,new T.ShaderMaterial({
  uniforms:{seconds:drift,pixels:scalePx},transparent:true,depthWrite:false,blending:T.AdditiveBlending,
  vertexShader:`uniform float seconds,pixels;varying float glow;
  void main(){
   vec3 p=position;
   float seed=dot(p,vec3(.715,3.14,.37)), t=seconds+seed;
   p.x+=sin(t*.73)*.66; p.y+=sin(t*.96)*.23; p.z+=cos(t*.35)*.42;
   vec4 v=modelViewMatrix*vec4(p,1.);
   float d=-v.z;
   glow=(.45+.55*pow(.5+.5*sin(t*2.1),4.))*smoothstep(.3,1.3,d)*(1.-smoothstep(9.,24.,d));
   gl_PointSize=clamp(pixels*(.05+.023*sin(seed))/max(.7,d),1.,38.);
   gl_Position=projectionMatrix*v;
  }`,
  fragmentShader:`varying float glow;
  void main(){
   vec2 q=gl_PointCoord-.5;
   float r=dot(q,q);
   gl_FragColor=vec4(1.,.76,.36,glow*(exp(-130.*r)+.41*exp(-16.*r)));
  }`
 }));S.add(dust);

 const cDust=dust.clone();cDust.position.set(0,-63,7);cDust.material=new T.PointsMaterial({color:0xaaffdb,size:.056,transparent:true,opacity:.62,depthWrite:false,blending:T.AdditiveBlending});cDust.visible=false;S.add(cDust);
 const keys=new Set(), pos=v(start.x,height(start.x,start.z),start.z),velocity=v(0,0,0),delta=v(0,0,0),look=v(0,0,0),target=v(0,0,0),view=v(0,0,0);
 let timer=0, old=0, yaw=0,pitch=0, mode='title', quest=createQuest(), fp=false, seenAt=-99, subtitle=-1, noticeUntil=0, frame=0, pointer=null, joystick=null, ax=0, az=0, pulse=0, aud=null, lastPrompt=null;
 let record={};
 try{record=JSON.parse(localStorage.getItem(storeKey)||'null')||{}}catch{}
 const saveRecord=()=>{try{localStorage.setItem(storeKey,JSON.stringify(record))}catch{}};
 if(record.choice)$('how').textContent='Field journal saved: '+(record.choice==='tell'?'you told the farm.':'you followed the signal.')+' You can replay with a different choice.';
 function sound(notes,level=.095){if(silenced||!aud||aud.state!=='running')return;
   for(let i=0;i<notes.length;i++){const when=aud.currentTime+i*.135,o=aud.createOscillator(),gain=aud.createGain();
     o.type='sine';o.frequency.value=notes[i];gain.gain.setValueAtTime(.001,when);gain.gain.exponentialRampToValueAtTime(level,when+.06);gain.gain.exponentialRampToValueAtTime(.001,when+1.45);o.connect(gain).connect(aud.destination);o.start(when);o.stop(when+1.5)}
 }
 function enable(){try{if(!aud)aud=new (window.AudioContext||window.webkitAudioContext)();aud.resume().catch(()=>{})}catch{}}
 function dimensions(){const w=W.clientWidth,h=W.clientHeight;if(!w||!h)return;render.setSize(w,h,false);cam.aspect=w/h;cam.updateProjectionMatrix()}
 addEventListener('resize',dimensions);dimensions();
 let tracking=true, sceneKind=null, silenced=false, movingArt=0, artistGrounded=true, sceneShot=null;
 const score=new Audio();score.preload='none';
 const reel=$('reel');
 let reelTimer=0;
 let livePreference=true;
 try{const saved=localStorage.getItem('trial-story-live-scenes');if(saved!==null)livePreference=saved==='true'}catch{}
 $('liveScenes').checked=livePreference;
 $('liveScenes').onchange=()=>{livePreference=$('liveScenes').checked;try{localStorage.setItem('trial-story-live-scenes',String(livePreference))}catch{}};
 function hideFilm(){
   clearTimeout(reelTimer);reel.onended=reel.onerror=reel.onplaying=reel.onwaiting=null;
   reel.pause();reel.removeAttribute('src');reel.load();$('reelView').hidden=true;
 }
 const near=(a,b)=>a.distanceToSquared(b)<.0005;
 function clear(){keys.clear();taps=0;dashed=false;combat.queued=0;ax=az=0;joystick=null;pointer=null;$('stick').firstElementChild.style.margin='0'}
 let doubleJump=false,extra=false,lastLeap=-1;
 try{doubleJump=!!JSON.parse(localStorage.getItem('trial-hollow'))?.unlocked}catch{}
 function jump(){
  if(mode!=='play'||mapped)return;
  enable();
  if(pos.y-terrain(pos.x,pos.z)<.19&&velocity.y<=0){velocity.y=6.4;extra=doubleJump&&!rush;lastLeap=timer;sound([392,523],.045)}
  else if(extra&&timer-lastLeap>.095){extra=false;flash=.38;velocity.y=5.8;sound([523,784,1047],.08)}
 }
 function say(s,d=4.8){$('notice').textContent=s;noticeUntil=timer+d}
 const specPoints=echoes.map((p,i)=>({...p,spec:chapters[i]}));
 const hearth={x:0,z:0}, heroRig=courier({cloth,gills,bump:strataBump}), hero=heroRig.root;
 const pip=courier({cloth,gills,bump:strataBump},true);
 S.add(hero,pip.root);pip.root.scale.setScalar(.72);
 const avatarShadow=mesh(new T.PlaneGeometry(1.68,1.32),new T.MeshBasicMaterial({color:0x12081a,alphaMap:halo,transparent:true,opacity:.66,depthWrite:false}),0,0,0);
 avatarShadow.rotation.x=-Math.PI/2;
 const flare=mat(0xffca54,.3,.05,{emissive:0xff9823,emissiveIntensity:2});
 const marks=Array.from({length:6},()=>{
   const g=new T.Group();S.add(g);
   mesh(geo.ring,flare,0,0,0,.52,.52,.52,g);
   mesh(new T.OctahedronGeometry(.17),flare,0,0,0,1,1.37,1,g);
   lightHalo(0xff9822,0,0,0,1.9,.56,g);g.visible=false;return g
 });
 const shock=mesh(new T.TorusGeometry(1,.024,8,70),new T.MeshBasicMaterial({color:0xff4930}),0,0,0);
 shock.visible=false;
 const lock=mesh(new T.RingGeometry(.88,1,56),new T.MeshBasicMaterial({color:0xff5276,transparent:true,opacity:.9,side:T.DoubleSide,depthWrite:false}),0,0,0);
 const field=mesh(new T.CylinderGeometry(1,1,.9,48,1,true),new T.MeshBasicMaterial({color:0xff295b,transparent:true,opacity:.32,side:T.DoubleSide,depthWrite:false}),0,0,0);
 lock.rotation.x=-Math.PI/2;field.visible=lock.visible=false;
 const enemy=new T.Group();S.add(enemy);
 const boss=guardians(enemy,stratum);
 const pickups=Array.from({length:3},()=>{
  const g=new T.Group();S.add(g);g.visible=false;
  mesh(geo.ring,flare,0,0,0,.44,.44,.44,g);
  mesh(new T.OctahedronGeometry(.14),flare,0,0,0,1,1.42,1,g);
  lightHalo(0xffca32,0,0,0,1.53,.56,g);return g
 });
 const pulseRing=mesh(geo.ring,new T.MeshBasicMaterial({color:0x92ffda,transparent:true,depthWrite:false}),0,0,0);
 pulseRing.rotation.x=-Math.PI/2;pulseRing.visible=enemy.visible=false;
 const trail=new T.InstancedMesh(new T.OctahedronGeometry(1),mat(0xffedaa,.5,0,{emissive:0xff9f34,emissiveIntensity:1.5}),18);
 trail.frustumCulled=false;S.add(trail);
 // Clusters of tiered gills frame the routes and give the camera close parallax.
 const grove=new T.Group();S.add(grove);
 const capUV=geo.cap.attributes.uv,capPos=geo.cap.attributes.position;
 for(let i=0;i<capUV.count;i++)capUV.setXY(i,.5+capPos.getX(i)*.49,.5+capPos.getZ(i)*.49);
 const fanMat=[0xffffff,0xaadfff,0xfd669c,0xffae16].map((c,i)=>mat(c,.61,0,{map:i===0?heroRig.capMap:i===1?pip.capMap:stratum,bumpMap:strataBump,bumpScale:.035,emissive:i===0?0xd74216:i===1?0x196edd:c,emissiveIntensity:.12}));
 const stemMat=mat(0xf5ce8b,.78,0,{map:gills});
 for(const [x,z,h,c] of [[-8.5,9,3.2,0],[6,8,3.6,3],[7,4,2.2,1],[-15,-2,6,0],[16,-8,5,1],[-10,-17,6.5,2],[9,-19,5,2],[-21,0,5,3],[4,-9,2,1],[-3,-5,2,3],[20,5,5,0]]){
  const y=height(x,z);
  for(let j=0;j<6;j++){
   const a=j*2.4,q=h*(j===0?1:.16+rand()*.38),r=j===0?0:.43+q*.57;
   const b=x+Math.cos(a)*r,d=z+Math.sin(a)*r;
   const top=height(b,d)+q*.86;
   mesh(geo.stem,stemMat,b,top-q*.48,d,q*.124,q,q*.124,grove);
   mesh(geo.ball,stemMat,b,top,d,q*.515,q*.071,q*.51,grove);
   mesh(geo.cap,fanMat[c],b,top+.04*q,d,q*.54,q*.225,q*.54,grove);
  }
  lightHalo([0xff974e,0x5ce4fa,0xe68cff,0xffc449][c],x,y+.71*h,z,1.04*h,.22,grove)
 }
 // Batch repeated static geometry into GPU instances without affecting quest actors.
 function batch(parent){
  const groups=new Map();
  for(const m of parent.children){
   if(!m.isMesh||m.isInstancedMesh||m.material.transparent||m===hero||m===shock||m===vault||m===valve)continue;
   const key=m.geometry.uuid+m.material.uuid;
   if(!groups.has(key))groups.set(key,[]);groups.get(key).push(m)
  }
  for(const all of groups.values()){
   if(all.length<4)continue;
   const first=all[0],set=new T.InstancedMesh(first.geometry,first.material,all.length);
   all.forEach((m,i)=>{m.updateMatrix();set.setMatrixAt(i,m.matrix);parent.remove(m)});
   set.castShadow=parent===grove||first.castShadow;set.receiveShadow=first.receiveShadow;parent.add(set)
  }
 }
 batch(grove);batch(S);batch(underground);batch(house);batch(gate);
 const bells=bellOrchard({scene:S,cam,hero,geo,mesh,height,mat,lightHalo,map:stratum,gills,batch,reduced,enable,sound,
  mute(toggle){if(toggle){silenced=!silenced;setSound()}return silenced},
  leave(){
   hero.rotation.z=0;flash=0;velocity.set(0,0,0);
   pos.set(orchard.x-3.4,height(orchard.x-3.4,orchard.z),orchard.z);
   hero.position.copy(pos);setPlay();updateHUD();pointTo(goal());route=-1;
   say(bells.won?'Bell shield ready. One hit is protected in each Story fight.':'Follow the gold rings back to the next signal.',3)
  }
 });
 function defend(){
  if(active||depth||rush||mode!=='play')return;
  if(mapped)map();
  hunt.rest();hunt.track=-1;hideGame();mode='orchard';fp=false;flash=0;movingArt=0;artistGrounded=true;
  pickups.forEach(o=>o.visible=false);pulseRing.visible=false;
  cam.fov=54;cam.updateProjectionMatrix();bells.show()
 }
 let active=null,waypoint=0,depth=false,flash=0,stageTwo=null,choice=null,mapped=false,themeBeat=-1,returnAt=0;
 const wild=wildlife({scene:S,hero,geo,mesh,mat,height,lightHalo,map:stratum,glow:halo,batch}),hunt=wild.game;
 const opener=location.hash==='#strike';
 hunt.opener=opener;
 // Only the porch light reaches Copper Wash. Leave distant lamps out of
 // the forward shading pass for the entire fight, including photo mode.
 if(opener){
  gateLight.visible=false;
  for(const beacon of beacons)beacon.lamp.visible=false;
 }
 const fx=effects(S);
 let combat=new Strike(),taps=0,dashed=false,clock=0,kick=0,comboUntil=0,count=0,wonAt=0,readyFight=!opener;
 function attack(){
  if(mode!=='play'||mapped||wonAt||active&&!active.spec.fight)return;
  enable();readyFight=true;taps=Math.min(3,taps+1)
 }
 $('attack').addEventListener('pointerdown',e=>{if(e.button===0)attack()});
 $('attack').onclick=e=>{if(!e.detail)attack()};
 $('followNote').onclick=()=>exitMode('whistle');
 function landing(enemy,counter){
  const m=combat.move;
  if(m===6)velocity.x=velocity.z=0;
  combat.impact();kick=reduced?0:m>2?.14:.074;
  if(!silenced)strikeSound(aud,m,true);
  fx.burst(pos,enemy,m===6);
  count=timer<comboUntil?count+1:1;comboUntil=timer+.88;
  label('combo',(counter?'Counter · ':count>1?count+'× ':'')+moves[m]);
  window.webkit?.messageHandlers?.impact?.postMessage(m>2?'heavy':'light')
 }
 function swing(dt){
  clock+=dt*60;
  while(clock>=1){
   clock--;
   const hit=combat.tick(taps>0,velocity.y>1||pos.y-terrain(pos.x,pos.z)>.24,dashed);
   if(taps)taps--;dashed=false;
   const m=combat.move;
   if(!m||combat.stop)continue;
   const foe=hunt.foe,enemy=foe||(active?.spec.fight?active.origin:null);
   if(combat.age===0&&!silenced)strikeSound(aud,m,false);
   if(m===6&&combat.age<contact[m])velocity.x=velocity.z=0;
   if(m===5&&combat.age<=contact[m])velocity.y=-15;
   if(enemy){
    const d=distance(enemy,pos)||.001,x=(enemy.x-pos.x)/d,z=(enemy.z-pos.z)/d;
    hero.rotation.y=Math.atan2(-x,-z);
    if(combat.age<contact[m]&&d<6.6){
     const shift=Math.min(Math.max(0,d-(foe?2.08:2.25)),m===6?.63:m===4?.48:m===5?.19:.112);
     pos.x+=shift*x;pos.z+=shift*z
    }
    if(!hit)continue;
    if(foe){
     const result=hunt.act(pos,{power:power[m],range:reach[m]/100,echo:m===6});
     if(['hit','clear','master','counter'].includes(result)){
      foe.kickUntil=hunt.time+.23;foe.kickX=x*.24*power[m];foe.kickZ=z*.24*power[m];
      landing(foe,result==='counter')
     }
     wildEvent(result)
    }else if(active.open&&d<=reach[m]/100+1.3){
     const result=step(active,pos,pos.y-terrain(pos.x,pos.z),0,true);
     if(result==='won'||result==='strike')landing(enemy,active.perfect);
     feedback(result)
    }
   }
  }
 }
 const outdoors=()=>!active&&!depth&&!rush;
 function focusHunt(i,travel=false){
   if(!outdoors()||mode!=='play')return;
   if(mapped)map();
   combat=new Strike();taps=0;dashed=false;count=comboUntil=0;readyFight=!opener;hunt.rest();hunt.track=i;route=-1;boost=0;dashUntil=0;
   if(travel){
    const s=sites[i],x=s.x-Math.sign(s.x)*(opener?2.8:7.6);
    pos.set(x,height(x,s.z),s.z);velocity.set(0,0,0);hero.position.copy(pos);
    clear();fp=false;setPlay()
   }
   syncHUD();pointTo(goal());hero.rotation.y=yaw;
   if(opener){
    wildEvent(hunt.tick(.001,pos,0));yaw=-.14;hero.rotation.y=Math.PI/2;
    say('Cinderhorn has Pip’s whistle. '+(touchUI?'Tap ATTACK':'Press J')+' three times to spin!',8);return
   }
   say(hunt.master?'Master rematch. Two extra hearts and faster attacks. Time starts on contact.':hunt.free(i)?'The keeper fled. Open the glowing case.':'Inés left three field cases. Follow the gold trail and watch for the keeper.',3.6)
 }
 function wildEvent(e){
   if(!e)return;
   const f=hunt.foe;
   if(e==='aggro'){
    route=-1;boost=0;pointTo(f);syncHUD();sound([220,196,147]);say('Chain three attacks. Strike on turquoise to counter.',2)
   }
   if(e==='cue'){
    sound([440,494],.08);
    if(opener)say(touchUI?'When DASH lights up, tap it.':'Press Shift when the bar flashes.',1.25)
   }
   if(e==='guard'){if(!opener||!f||f.phase!=='windup')say('Shell closed! Watch the bar.',.58);sound([130,98],.07)}
   if(e==='hurt'){
    $('burst').hidden=false;$('burst').style.animation='none';void $('burst').offsetWidth;$('burst').style.animation='';
    sound([147,98]);say('Hit! Jump or dash clear of red.',1.15)
   }
   if(e==='lost'){focusHunt(hunt.track,true);say(opener?'Try again. Attack on turquoise to break the shell!':'Back at the trailhead. Your finds are safe.',2.5);sound([196,147,98])}
   if(e==='leave'){combat=new Strike();taps=0;syncHUD();route=-1;say('Escaped. Return to try again.',1.5)}
   if(e==='perfect'){
    combat.prime();taps=0;dashed=false;velocity.x=velocity.z=0;
    flash=.4;dashUntil=timer;count=0;
    sound([587,880,1174],.11);
    say(touchUI?'Perfect dodge! Tap ECHO!':'Perfect dodge! Press J!',.95)
   }
   if(e==='avoid'){sound([494,659],.045);say('Clear! Strike now.',.82)}
   if(e==='far'){pointTo(f);say('Move closer to strike.',1)}
   if(['hit','counter','clear'].includes(e)){
    flash=.38;
    if(f)hero.rotation.y=Math.atan2(pos.x-f.x,pos.z-f.z);
    sound(e==='hit'?[247,392]:[440,660,880],.1);
    if(e==='counter')say('Counter! Double damage.',1.15);
    else if(e==='hit'&&combat.move===6)say('Echo Break! Four damage.',.85)
   }
   if(e==='clear'&&opener){
    $('notice').textContent='';
    wonAt=timer;flash=.41;sound([440,659,880]);label('objective','Whistle recovered');label('hint','Listen…');return
   }
   if(e==='clear'){
    wild.save();syncHUD();route=-1;pointTo(goal());say('The case is unlocked. Get close and open it.',3.4)
   }
   if(e==='master'){
    const ok=wild.save();syncHUD();route=-1;pointTo(goal());flash=.4;sound([440,659,880,1318]);
    say('Master clear · '+hunt.elapsed.toFixed(2)+'s · Best '+hunt.best[hunt.last].toFixed(2)+'s'+(ok?'':' · Not saved'),5)
   }
   if(e==='treasure'){
    const s=sites[hunt.opened];const ok=wild.save();boost=0;
    syncHUD();route=-1;pointTo(goal());sound([392,494,587,784,988],.08);
    say(s.gear+' · '+s.perk+(ok?'':' Saving unavailable.'),4);
    $('relicName').textContent=s.gear;$('relicText').textContent=s.note;$('relic').hidden=false;
   }
 }
 function huntHUD(){
   const f=hunt.foe,k=touchUI?'':'E · ',site=sites[hunt.track];
   if(!site)return false;
   if(f){
    const danger=f.phase==='windup',counter=danger&&f.left<.51,can=hunt.ready<=hunt.time,close=distance(f,pos)<=hunt.reach;
    label('task','♥'.repeat(hunt.hp)+'♡'.repeat(3-hunt.hp)+(hunt.master?' '+(hunt.time-hunt.started).toFixed(1)+'s':''));
    label('objective',f.site.beast+'  ·  '+f.hp+' / '+f.max);
    label('listen',!can?'…':counter?'COUNTER':hunt.armored?'GUARD':'PULSE');
    $('listen').classList.toggle('ready',can&&close&&!hunt.armored);
    if(combat.echo){label('hint',touchUI?'Tap ECHO to strike back':'J · Echo Break');return true}
    if(hunt.evadeNow(pos)&&timer>=dashUntil){label('hint',touchUI?'DASH now!':'Shift · Dodge now!');return true}
    if(opener&&danger){
     label('hint',counter?(touchUI?'Counter or wait for DASH':'Counter or wait for Shift'):(touchUI?'Jump clear or wait for DASH':'Jump clear or wait for Shift'));
     return true
    }
    if(opener&&!readyFight){label('hint',touchUI?'ATTACK ×3 · Jump + attack to slam':'J ×3 to spin · Space + J to slam');return true}
    label('hint',counter&&can&&close?k+'Counter now!':danger?(f.bomb?'Jump out of the circle!':'Avoid the red charge!'):!close?'Close in to strike':hunt.armored?'Wait for turquoise':touchUI?'Chain attacks • Dash + attack to hook':'J ×3 combo · Shift + J hook · Space + J slam');
    return true
   }
   const open=hunt.chest(pos);
   label('listen',open?'OPEN':'LOOK');$('listen').classList.toggle('ready',!!open);
   label('hint',open?k+'Open the case':hunt.free(site.id)?'Approach the unlocked case':touchUI?'Move toward the gold trail':'W · Follow the gold trail');
   return true
 }
 const terrain=(x,z)=>depth?-64:height(x,z);
 const goal=()=>active?targetOf(active):depth?hearth:hunt.goal||(waypoint===3?relay:echoes[waypoint]);
 const chosen=()=>[0,1,2].find(i=>!quest.heard.has(i))??3;
 const label=(id,s)=>{if($(id).textContent!==s)$(id).textContent=s};
 function syncHUD(){
  if(outdoors()&&hunt.goal){
   $('quest').firstElementChild.textContent=opener?'PROLOGUE  ·  COPPER WASH':hunt.master?'MASTER REMATCH':'WILD HUNT  ·  '+sites.filter(s=>hunt.has(s.id)).length+' / 3';
   label('objective',sites[hunt.track].name);
   [...$('pips').children].forEach((p,i)=>p.classList.toggle('filled',hunt.has(i)));
   $('task').hidden=!hunt.foe;$('guide').hidden=false;return
  }
  const second=rush?'BOSS RUSH':depth?'CHAPTER 02':'CHAPTER 01';
  $('quest').firstElementChild.textContent=second+'  ·  '+(depth?(choice==='tell'?'THE WINCH':'THE DIVE'):'THE SILENT BASIN');
  const spec=active?.spec;
  label('objective',spec?.title??(waypoint===3?'Open the buried relay':chapters[waypoint].title));
  [...$('pips').children].forEach((p,i)=>p.classList.toggle('filled',spec?.fight?i<active.lives:quest.heard.has(i)));
  $('task').hidden=!active;
  $('guide').hidden=false;
  $('listen').classList.toggle('ready',!!active?.open);
 }
 function updateHUD(){waypoint=chosen();syncHUD()}
 function pointTo(dest){yaw=Math.atan2(pos.x-dest.x,pos.z-dest.z);pitch=.04;tracking=false}
 function setPlay(){
  clear();mode='play';$('top').hidden=$('quest').hidden=$('guide').hidden=false;
  $('touch').hidden=!touchUI;$('cross').hidden=!fp;hero.visible=!fp;tracking=false;
  $('camera').textContent=fp?'1ST':'3RD';cam.fov=58;cam.updateProjectionMatrix()
 }
 function hideGame(){
  ['quest','top','touch','cross','guide','task'].forEach(id=>$(id).hidden=true);
  $('notice').textContent='';trail.visible=false;clear()
 }
 function beginTrial(spec,origin){
   hunt.rest();hunt.track=-1;active=mission(spec,origin);evade=queuedPulse=dashUntil=0;
   if(spec.fight){
    active.bell=!rush&&bells.won;
    try{active.ward=JSON.parse(localStorage.getItem('trial-run-1'))?.bells?.some(v=>v===3)}catch{}
   }syncHUD();pointTo(goal());say(spec.intro,5.5);sound([220,330,440]);
   if(spec.fight){
     velocity.set(0,0,0);
     const d=distance(pos,origin);
     if(d<2.45){pos.z=origin.z+3.3;pos.x=origin.x;pos.y=terrain(pos.x,pos.z);pointTo(origin)}
   }
 }
 function activate(){
   if(mode!=='play'||mapped)return;enable();
   if(opener){if(wonAt)return;readyFight=true}
   if(outdoors()&&(hunt.foe||hunt.chest(pos))){wildEvent(hunt.act(pos));return}
   if(!active&&!depth&&!rush&&distance(pos,orchard)<2.85){defend();return}
   if(active){
    if(active.spec.fight){
     if(!active.mark&&!active.open&&active.touched&&!active.hit){queuedPulse=timer+.16;return}
     feedback(step(active,pos,pos.y-terrain(pos.x,pos.z),0,true))
    }
    else if(!active.spec.jump)dash();
    else jump();
    return
   }
   const n=nearby(quest,pos);
   if(!n){pointTo(goal());say('The amber trail points to your next stop.',2);return}
   if(n.type==='echo'&&n.i!==chosen()){
     updateHUD();pointTo(goal());say('The signal breaks up. Find the '+chapters[waypoint].name+' first.',3);return
   }
   if(n.type==='echo'){waypoint=n.i;beginTrial(chapters[n.i],echoes[n.i]);return}
   if(n.locked){say('The relay needs all three signals. The map shows what’s missing.');return}
   interact(quest,pos);hideGame();reward()
 }
 let evade=0,evadeSide=1,queuedPulse=0,dashUntil=0,rush=false,perfect=0,damage=0,elapsed=0,route=-1,chain=0,boost=0;
 function race(second){
  cam.fov=58;cam.updateProjectionMatrix();
  enable();tidy();rush=true;depth=second;fp=false;
  if(!second){perfect=damage=elapsed=0}
  $('results').hidden=$('overlay').hidden=true;
  const spec=second?endings.tell:chapters[2],o=second?hearth:echoes[2];
  stageTwo=spec;pos.set(o.x,terrain(o.x,o.z+3.6),o.z+3.6);
  velocity.set(0,0,0);hero.position.copy(pos);hero.rotation.y=0;
  setPlay();beginTrial(spec,o)
 }
 $('rush').onclick=$('retry').onclick=()=>race(false);
 let lastNote=0,replyAt=0,answered=false;
 function closeCoda(){
  if(mode!=='coda')return;
  if(location.hash==='#encore'){exitMode('home');return}
  mode='results';$('letterbox').hidden=$('answer').hidden=true;
  $('results').hidden=false;$('returnJourney').focus();
  $('skip').onclick=()=>endScene();pulseRing.visible=false;
 }
 function answer(){
  if(mode!=='coda'||timer<replyAt||lastNote>=3)return;
  enable();sound([[392],[494],[587]][lastNote],.14);
  lastNote++;replyAt=timer+(lastNote===3?4.6:.38);
  label('answer','Whistle back   '+lastNote+' / 3');
  if(lastNote===3){
   $('answer').hidden=true;
   label('shot','THE FOURTH LIGHT');
   label('subtitle',record.choice==='follow'?'Inés · “I held my breath down there. Then I heard you both singing through the walls.”':'Inés · “I climbed the first rope. Pip, who was holding the second one?”');
   sound([196,247,294],.05)
  }
 }
 $('answer').onclick=answer;
 window.addEventListener('keydown',e=>{
  if(mode!=='coda'||e.repeat)return;
  if(e.key==='Escape')closeCoda();
  if(e.code==='Space'||e.code==='KeyE'){e.preventDefault();answer()}
 });
 function coda(){
  $('overlay').hidden=true;answered=false;mode='coda';depth=false;lastNote=0;replyAt=returnAt=timer;
  $('results').hidden=true;$('letterbox').hidden=$('answer').hidden=false;
  $('skip').onclick=closeCoda;label('answer','Whistle back   0 / 3');
  label('shot','SONORAN SUNRISE');label('subtitle','Pip · “I knew those three notes even in the dark. Can we do them once more?”');
  sound([392,494,587],.11);hero.visible=true;movingArt=0;artistGrounded=true;
  cam.fov=47;cam.updateProjectionMatrix();$('answer').focus()
 }
 function finishRace(){
  hideGame();mode='results';$('results').hidden=false;
  const score=Math.max(1,Math.round(3000+perfect*500-elapsed*20-damage*250));
  let best=score;
  try{best=Math.max(score,Number(localStorage.getItem('trial-rush-best'))||0);localStorage.setItem('trial-rush-best',best)}catch{}
  label('rank',damage===0?'Untouchable!':'Basin saved!');
  label('scoreline',score+' points · Best '+best+' · '+elapsed.toFixed(1)+'s · '+perfect+' perfect counters · '+damage+' hits taken')
  coda()
 }
 function speedTrail(t){
  const show=outdoors()&&!hunt.foe;
  $('dash').hidden=!show&&!active?.spec.fight;
  if(active?.spec.fight)label('dash',t<dashUntil?'…':'DODGE');
  if(hunt.foe){$('dash').hidden=false;label('dash',t<dashUntil?'…':'DASH')}
  if(!show){pickups.forEach(g=>g.visible=false);route=-1;boost=0;return}
  if(route!==waypoint){
   route=waypoint;chain=0;
   const end=goal();
    if(distance(pos,end)<6.7){pickups.forEach(o=>o.visible=false);return}
   pickups.forEach((g,i)=>{
    const f=(i+1)*.216,x=pos.x+(end.x-pos.x)*f,z=pos.z+(end.z-pos.z)*f;
    g.position.set(x,terrain(x,z)+.85,z);g.visible=true
   })
  }
  pickups.forEach(g=>{
   if(!g.visible)return;
   g.rotation.y=yaw;g.rotation.z=t;
   if(distance(pos,g.position)<hunt.magnet){
    g.visible=false;chain++;sound([440+chain*110],.07);flash=.18;
    if(chain===3){boost=t+3;dashUntil=0;sound([660,880,1100]);say('Spore rush! Three seconds of speed.',1.4)}
   }
  });
  label('dash',t<dashUntil?'…':'DASH');

 }
 function sprint(){
  if(mode!=='play'||mapped||timer<dashUntil||wonAt)return;
  enable();
  if(active?.spec.fight){
   evadeSide=(ax<-.18||keys.has('ArrowLeft')||keys.has('KeyA'))?-1:1;
   if(active.mark)$('notice').textContent='';
   dashed=true;evade=.21;dashUntil=timer+1.05;flash=.38;sound([330,660],.062);
   return
  }
  if(active)return;
  dashed=true;hunt.dodge(pos);dashUntil=timer+hunt.dash;flash=.32;
  const a=delta.lengthSq()>.1?Math.atan2(-delta.x,-delta.z):yaw;
  velocity.x=-Math.sin(a)*42;velocity.z=-Math.cos(a)*42;sound([440,880])
 }
 $('dash').addEventListener('pointerdown',e=>{if(e.button===0)sprint()});
 $('dash').onclick=e=>{if(!e.detail)sprint()};
 addEventListener('keydown',e=>{if(e.key==='Shift'&&!e.repeat)sprint()});

 function dash(){
   if(timer<dashUntil)return;
   dashUntil=timer+.92;const d=goal(),length=distance(pos,d)||1;
   velocity.x=(d.x-pos.x)/length*21;velocity.z=(d.z-pos.z)/length*21;flash=.24;sound([390,784],.045)
 }
 function tidy(){evade=queuedPulse=0;active=null;field.visible=lock.visible=enemy.visible=shock.visible=false;marks.forEach(o=>o.visible=false);$('task').hidden=true}
 function feedback(event){
   if(!event)return;
   if(event==='strike'||event==='won'&&active.spec.fight){
    boss.strike(timer);
    if(active.perfect){perfect++;sound([740,988,1480]);if(event==='won')say('Perfect counter!',.86)}
   }
   if(event==='escape'){flash=.28;sound([660,990],.07);say('Clear! Watch the next wave.',.85);return}
   if(event==='strike'){sound([196,147,98],.12);say(touchUI?'Tap DODGE to escape the circle!':'Shift to dodge out of the circle!',1.04)}
   if(event==='hurt'&&active.bell){active.bell=false;active.lives++;flash=.42;sound([523,784,1046]);say('The orchard bell blocked the hit!',1.4);return}
   if(event==='hurt'&&active.ward){
    active.ward=false;active.lives++;flash=.42;sound([440,660,880]);say('Pip’s bells absorbed the hit!',1.45);return
   }
   if(event==='hurt'||event==='reset')damage++;if(event==='reset'&&rush)perfect=0;
   if(event==='won'){
     const spec=active.spec;
     tidy();flash=.43;sound([294,370,440,587]);
     if(rush){if(depth)finishRace();else race(true);return}
     if(depth){
       record.endings=[...new Set([...(record.endings||[]),choice])];saveRecord();
       mode='reunion';returnAt=timer;hideGame();$('letterbox').hidden=false;
       $('shot').textContent=choice==='tell'?'THE LINE HOLDS':'THE LAST BREATH';
       $('subtitle').textContent=choice==='tell'?'Pip • Pull! I can see her light!':'Inés • Give me your hand. Feel it breathing?';
       $('skip').onclick=showEnd;return
     }
     const i=chapters.indexOf(spec);
     interact(quest,echoes[i]);beacons[i].beam.visible=false;beacons[i].lamp.intensity=2;
     record.progress=[...quest.heard];saveRecord();updateHUD();pointTo(goal());say(spec.finish,7);return
   }
   if(event==='spark'||event==='strike'||event==='dodge'){
    flash=.36;sound(event==='dodge'?[392,523]:[294,440,587]);if(event!=='strike')$('notice').textContent='';
    if(event==='spark'){velocity.x=velocity.z=0;pointTo(goal())}return
   }
   if(event==='hurt'||event==='reset'){
    $('burst').hidden=false;setTimeout(()=>$('burst').hidden=true,480);sound([135,90]);
    say(event==='hurt'?(active.impact==='mark'?'Dodge sideways after your counter.':'Jump as the wave reaches your boots!'):'Try again. Jump the wave, then pulse on gold.',2);return
   }
   if(event==='relight')pointTo(goal());
   say(({wait:'Wait for the gold eye.',closer:'Move within five metres to pulse.',relight:'The flame went out. Follow the sparks to try again.'})[event],2)
 }
 function descend(path){
   depth=true;choice=path;record.choice=path;saveRecord();
   $('camera').textContent='3RD';$('cross').hidden=true;stageTwo=endings[path];cam.far=85;fp=false;
   $('decision').hidden=$('finish').hidden=$('letterbox').hidden=true;
   pos.set(0,-64,5);velocity.set(0,0,0);hero.position.copy(pos);hero.rotation.y=0;
   setPlay();beginTrial(stageTwo,hearth);enable()
 }
 function showEnd(){
   if(mode!=='reunion')return;
   mode='complete';$('letterbox').hidden=true;$('finish').hidden=false;
   $('finalName').textContent=choice==='tell'?'A second rope':'The basin breathes';
   $('lastLine').textContent=stageTwo.finish;
   $('skip').onclick=()=>endScene();$('other').focus()
 }
 $('other').onclick=()=>descend(choice==='tell'?'follow':'tell');
 $('onward').onclick=()=>exitMode('next');
 $("returnJourney").onclick=()=>exitMode("next");
 $('restart').onclick=()=>{location.replace('signal-basin.html#library');location.reload()};
 const marker=document.createElement('canvas'),atlas=new Image();
 marker.width=marker.height=112;marker.id='runnerPin';atlas.src='runner.webp';
 const ink=marker.getContext('2d');
 function map(){
   if(mode!=='play')return;
   mapped=!mapped;gpuBudget.summary();clear();$('mapPanel').hidden=!mapped;
   if(!mapped)return;
   if(opener){
    for(const id of ['chart','wildList','masterList','quit','hollowTrip'])$(id).hidden=true;
    label('mapName','The stolen whistle');
    label('mapText',touchUI?'Tap Attack three times to spin. Dash at the last flash of the blast, then tap Echo.':'J three times to spin. Shift at the last flash of the blast, then J for Echo Break.');
    return
   }
   const places=depth?[{...hearth,spec:stageTwo}]:[...specPoints,{...relay,spec:{name:'Relay'}}];
   const chart=$('chart');chart.replaceChildren();$('mapName').textContent=depth?'The Heart':'Silent Basin';
   const locate=(el,p)=>{el.style.left=(depth?50+p.x*4:50+p.x*1.67)+'%';el.style.top=(depth?50+p.z*4:55+p.z*1.86)+'%';chart.append(el)};
   places.forEach((p,i)=>{
    const b=document.createElement('button');b.textContent=(!depth&&quest.heard.has(i)?'✓ ':'')+p.spec.name;
    b.classList.toggle('selected',depth||waypoint===i);
    b.onclick=()=>{
      if(active||(!depth&&quest.heard.has(i))){$('mapText').textContent=active?'Finish or leave the current challenge first.':chapters[i].finish;return}
      if(i!==chosen()){$('mapText').textContent='Recover the signal at the '+chapters[chosen()].name+' first.';return}
      hunt.track=-1;hunt.rest();route=-1;waypoint=i;pointTo(p);syncHUD();map()
    };locate(b,p)
   });
   if(!depth&&!rush&&!active){
    const b=document.createElement('button');b.textContent=(bells.won?'✓ ':'')+'Bell Orchard';b.onclick=defend;locate(b,orchard)
   }
   $('wildList').hidden=!outdoors();$('wildList').replaceChildren();
   if(outdoors()){
    for(const s of sites){
     const b=document.createElement('button');b.className='wildPin';b.textContent=hunt.has(s.id)?'✓':String(s.id+1);
     b.setAttribute('aria-label',s.name);locate(b,s);
     const link=document.createElement('button');link.className='quiet';
     link.textContent=hunt.has(s.id)?'✓ '+s.gear:(s.id+1)+' · '+s.name;
     link.onclick=b.onclick=()=>{
      if(hunt.has(s.id)){$('mapText').textContent=s.perk+' '+s.note;return}
      if(hunt.foe){$('mapText').textContent='Move away from the keeper before travelling.';return}
      focusHunt(s.id,true)
     };
     $('wildList').append(link)
    }
   }
   $('masterList').replaceChildren();$('masterList').hidden=!outdoors()||hunt.loot!==7||!!hunt.foe;
   if(!$('masterList').hidden){
    for(const s of sites){
     const b=document.createElement('button');b.className='quiet';
     b.textContent=s.beast+' · '+(hunt.best[s.id]?hunt.best[s.id].toFixed(2)+'s':'Rematch');
     b.onclick=()=>focusHunt(s.id,true);$('masterList').append(b)
    }
   }
   locate(document.createElement('i'),pos);locate(marker,pos);
   $('mapText').textContent=active?active.spec.intro:'Your runner marks your position. Tap the next signal to face it. Tap a checkmark to reread a clue.';
   $('hollowTrip').hidden=!!(active||depth||rush);
   $('hollowTrip').textContent=doubleJump?'Replay Hollow':'Lantern Hollow';
   if(outdoors()&&hunt.loot===7&&!hunt.foe)$('mapText').textContent='All three cases recovered. Pick a timed rematch or tap an item to read its note.';
   else if(!active&&!depth&&!rush&&hunt.goal)$('mapText').textContent=hunt.foe?'Move away from the keeper to retreat.':'Tap a numbered case to travel there. Tap a checkmark to read the field note.';
   else if(!active&&!depth&&!rush)$('mapText').textContent=doubleJump?'Moth wings unlocked. Jump again in the air for a second lift.':'Follow a signal or visit Lantern Hollow to learn a second jump.';
   $('quit').hidden=!active;$('quit').textContent=rush?'Exit rush':depth?'Change path':'Leave challenge';$('mapBack').focus()
 }
 $('hollowTrip').onclick=()=>{if(mapped&&!active&&!depth&&!rush)exitMode('hollow')};
 $('mapBtn').onclick=$('mapBack').onclick=map;
 $('quit').onclick=()=>{if(rush){exitMode();return}map();tidy();if(depth){hideGame();showDecision()}else updateHUD()};
 $('music').onclick=()=>{enable();silenced=!silenced;setSound();$('music').textContent=silenced?'×':'♪';sound([330,440])};
 function adventure(dt,t){
   if(rush)elapsed+=dt;
   let alt=pos.y-terrain(pos.x,pos.z);
   if(active){
    const pulseNow=queuedPulse>t&&active.touched&&active.time+dt-active.contact>=.09;
    if(pulseNow)queuedPulse=0;
    feedback(step(active,pos,alt,dt,pulseNow));
    if(active?.open&&['Wait for the gold eye.','Jump as the wave reaches your boots!'].includes($('notice').textContent))$('notice').textContent='';
   }
   if(mode!=='play')return;
   if(opener&&wonAt){
    if(t-wonAt>.88){hideGame();mode='whistle';$('whistle').hidden=false;$('followNote').focus()}
    return
   }
   if(outdoors()&&readyFight)wildEvent(hunt.tick(dt,pos,alt));
   $('attack').hidden=!!active&&!active.spec.fight;
   speedTrail(t);
   const dest=goal(),dist=distance(pos,dest),n=nearby(quest,pos);
   const bearing=Math.atan2(dest.x-pos.x,pos.z-dest.z)+yaw;
   $('guide').firstElementChild.style.transform='rotate('+(bearing-Math.PI/2)+'rad)';
   $('guide').lastElementChild.textContent=Math.round(dist)+' m';
   trail.visible=dist>2&&!active?.spec.fight&&!hunt.foe;
   for(let i=0;i<18&&trail.visible;i++){
     const k=(i+(t*.87)%1)/18,x=pos.x+(dest.x-pos.x)*k,z=pos.z+(dest.z-pos.z)*k;
     dummy.position.set(x,terrain(x,z)+.27+.08*Math.sin(i*.6+t*3),z);
     dummy.rotation.set(0,t,0);dummy.scale.setScalar(.046+.056*k);dummy.updateMatrix();trail.setMatrixAt(i,dummy.matrix)
   }
   if(trail.visible)trail.instanceMatrix.needsUpdate=true;
   if(flash>0){flash=Math.max(0,flash-dt);pulseRing.visible=true;pulseRing.position.copy(pos);pulseRing.position.y+=.35;pulseRing.material.opacity=flash*2;pulseRing.scale.setScalar(.3+(.43-flash)*7)}
   else pulseRing.visible=false;
   const beat=Math.floor(t/.49);
   if(beat!==themeBeat){themeBeat=beat;const seq=depth?[146,220,293,329,440,392,329,220]:[196,294,370,440,392,330,294,247];if(beat%2===0||active)sound([seq[beat%8]/2,seq[(beat+3)%8]],.026)}
   if(!active){
     if(distance(pos,orchard)<2.85&&!rush&&!depth){
      label('listen','GUARD');$('listen').classList.add('ready');label('hint',(touchUI?'Tap GUARD':'E')+' · Defend Bell Orchard');return
     }
     if(outdoors()&&(hunt.foe||opener||!n)&&huntHUD())return;
     const action=n?.type==='echo'?chapters[n.i].action:n?'OPEN':'LOOK';
     label('listen',action);$('listen').classList.toggle('ready',!!n);
     label('hint',n?(touchUI?'Tap ':'E · ')+action+'  /  '+(n.type==='echo'?chapters[n.i].name:'Relay'):t<boost?'Spore rush · '+Math.ceil(boost-t)+'s':chain<3?'Gold rings '+chain+'/3 · '+(touchUI?'Dash':'Shift to dash'):'Follow the trail');return
   }
   const {spec,n:count,lives,wave,origin,open}=active;
   const key=touchUI?'':'E · ';
   if(spec.fight){
    const y=terrain(origin.x,origin.z);
    enemy.visible=true;enemy.position.set(origin.x,y+1.7+.17*Math.cos(t*3),origin.z);enemy.rotation.y=Math.atan2(pos.x-origin.x,pos.z-origin.z);
    boss.update(active,t,depth);
    shock.material.color.setHex(active.inward?0x40ebff:0xff3921);
    if(active.eta<=.48&&!active.touched&&active.cue!==active.cycle){
     active.cue=active.cycle;sound([880,1100],.09)
    }
    if(rush)label('objective',depth?'2 / 2 · The Heart':'1 / 2 · Gatekeeper');
    if(rush)label('mapBtn','Pause');
    [...$('pips').children].forEach((p,i)=>p.classList.toggle('filled',i<lives));
    const mark=active.mark;
    lock.visible=field.visible=!!mark;
    if(mark){
     const h=terrain(mark.x,mark.z),k=1-mark.left/mark.duration;
     lock.position.set(mark.x,h+.22,mark.z);lock.scale.setScalar(mark.radius);
     field.position.set(mark.x,h+.46,mark.z);field.scale.set(mark.radius,1+k,mark.radius);
     field.material.opacity=.16+.38*k;
     lock.material.color.setHex(distance(mark,pos)>mark.radius?0x5fffe5:0xff3152)
    }
    shock.visible=!mark&&wave>0&&wave<9;shock.position.set(origin.x,y+.15,origin.z);shock.scale.set(wave,wave,1);
    // Project the expanding wave onto the same height field used for jumping.
    const geo=shock.geometry,verts=geo.attributes.position;
    for(let i=0;i<verts.count;i++){
      const u=verts.getX(i)*wave,w=verts.getY(i)*wave;
      verts.setZ(i,terrain(origin.x+u,origin.z-w)-y+.055*Math.sin((i/71|0)*Math.PI/4))
    }
    verts.needsUpdate=true;shock.rotation.x=-Math.PI/2;shock.frustumCulled=false;
    label('task',(active.bell?'♫ ':'')+(active.ward?'◆ ':'')+'♥ '+lives+'   '+count+'/3'+(rush?' · '+Math.floor(elapsed)+'s':''));
    label('hint',mark?distance(mark,pos)>mark.radius?'Stay clear!':touchUI?'DODGE NOW!':'Shift · DODGE!':open?dist>5.2?'Close in to strike!':active.perfect?key+'COUNTER now!':key+'PULSE now!':active.hit?'Next wave incoming':active.eta<.49&&!active.touched?'JUMP NOW!':active.inward?'Blue ring closing in':'Red ring moving out');
    label('listen','PULSE');$('listen').classList.toggle('ready',open);return
   }
   marks.forEach((o,i)=>{
     o.visible=i>=count&&i<spec.trail.length;if(!o.visible)return;
     const [x,z]=spec.trail[i];o.position.set(x,terrain(x,z)+(spec.jump?1.43:.86)+.07*Math.sin(3*t+i),z);
     o.rotation.y=t*1.9;o.scale.setScalar(i===count?1:.38)
   });
   label('task',(spec.limit?Math.ceil(spec.limit-active.time)+'s  ':'')+count+'/'+spec.trail.length);
   label('listen',spec.jump?'LEAP':'DASH');label('hint',spec.jump?'Jump through the bright spark':key+'DASH toward the next flame');
   $('listen').classList.toggle('ready',timer>=dashUntil);
 }
 function showDecision(){mode='decision'; clear(); cam.position.set(2.35,-58.4,7.05); cam.lookAt(0,-62.26,0); cam.fov=53; cam.updateProjectionMatrix(); hero.position.set(1.85,-63.98,4.86); hero.visible=true;$('earned').hidden=true;$('decision').hidden=false;$('letterbox').hidden=true;$('replay').hidden=true;$('outcome').textContent='';$('decision').querySelectorAll('[data-choice]').forEach(b=>b.disabled=false);$('decision').querySelector('button')?.focus()}
 function launch(continuous=false){
   hunt.rest();hunt.track=-1;depth=false;tidy();cam.far=140;record.progress=[];saveRecord();
   $('earned').hidden=true;clear();enable();quest=createQuest();updateHUD();mode='play';fp=false;yaw=pitch=0;pos.set(start.x,height(start.x,start.z),start.z);velocity.set(0,0,0);if(!continuous)cam.position.set(0,pos.y+2.75,pos.z+5.35);cam.fov=58;cam.updateProjectionMatrix();tracking=continuous;hero.visible=true;hero.rotation.y=0;
   [{id:'overlay',hidden:true},{id:'decision',hidden:true},{id:'letterbox',hidden:true},{id:'top',hidden:false},{id:'quest',hidden:false},{id:'touch',hidden:!touchUI}].forEach(o=>$(o.id).hidden=o.hidden);
   $('cross').hidden=true;$('camera').textContent='3RD';beacons.forEach(b=>{b.beam.visible=true;b.lamp.intensity=8});pointTo(goal());hero.rotation.y=yaw;say('Three short notes. Pip’s whistle. It’s coming from the dry well!',4)
 }
 function reward(){
   const updated=grantChapterFilm(quest,record);if(!updated)return;
   record=updated;saveRecord();mode='earned';clear();$('notice').textContent='';$('touch').hidden=true;$('quest').hidden=true;$('top').hidden=true;$('cross').hidden=true;
   $('earned').hidden=false;$('watchEarned').focus();sound([110,165,220],.09);$('watch').hidden=false;
 }
 function setSound(){try{localStorage.setItem('trial-muted',JSON.stringify(silenced))}catch{}
 $('music').textContent=silenced?'×':'♪';score.muted=reel.muted=silenced;for(const id of ['sceneSound','reelSound']){$(id).textContent=silenced?'Sound off':'Sound on';$(id).setAttribute('aria-pressed',String(!silenced))}}
 function endScene(continuous=false){
   const ended=sceneKind;sceneKind=null;score.pause();if(mode==='film')hideFilm();$('letterbox').hidden=true;$('sceneFade').style.opacity='0';
   if(ended==='opening'){launch(continuous);return}
   if(ended==='earned'){showDecision();return}
   mode='title';cam.fov=58;cam.updateProjectionMatrix();$('overlay').hidden=false;$('quest').hidden=false;$('top').hidden=false;$('watch').focus()
 }
 function beginScene(kind){
   if(kind==='journal'&&!hasChapterFilm(record))return;
   if(livePreference){beginLive(kind);return;}
   sceneKind=kind;mode='film';clear();enable();
   ['earned','overlay','decision','touch','quest','top','cross','letterbox'].forEach(id=>$(id).hidden=true);
   $('notice').textContent='';$('sceneFade').style.opacity='0';$('reelView').hidden=false;
   setSound();
   const fallback=()=>{if(mode!=='film')return;hideFilm();beginLive(kind)};
   let lastTime=-1;
   const watchdog=()=>{clearTimeout(reelTimer);lastTime=reel.currentTime;reelTimer=setTimeout(()=>{if(reel.currentTime<=lastTime+.1)fallback()},4500)};
   reel.onplaying=()=>clearTimeout(reelTimer);reel.onwaiting=watchdog;reel.onerror=fallback;
   reel.onended=()=>{if(mode==='film')endScene()};
   reel.src=kind==='opening'?'materials/prologue-film.mp4':'materials/fourth-light-reward.mp4';
   watchdog();reel.play().catch(fallback);$('reelSkip').focus({preventScroll:true});
 }
 function beginLive(kind){
   if(kind==='journal'&&!hasChapterFilm(record))return;
   enable();clear();sceneKind=kind;mode='scene';seenAt=performance.now();subtitle=-1;pulse=0;sceneShot=null;
   ['earned','overlay','decision','touch','quest','top','cross'].forEach(id=>$(id).hidden=true);
   $('notice').textContent='';$('letterbox').hidden=false;$('shot').textContent='';$('subtitle').textContent='';$('sceneFade').style.opacity='1';
   score.src=kind==='opening'?'materials/intro-score.m4a':'materials/reward-score.m4a';setSound();score.play().catch(()=>{});
   $('skip').focus({preventScroll:true});
 }
 $('sceneSound').onclick=$('reelSound').onclick=()=>{silenced=!silenced;setSound()};$('reelSkip').onclick=()=>{if(mode==='film')endScene()};
 document.addEventListener('keydown',e=>{if(e.key==='Escape'&&mode==='reunion')showEnd();else if(e.key==='Escape'&&(mode==='scene'||mode==='film'))endScene()});
 $('start').onclick=()=>{delete record.choice;beginScene('opening')};$('replay').onclick=()=>beginScene('opening');$('watch').onclick=()=>beginScene('journal');
 $('watchEarned').onclick=()=>beginScene('earned');$('continueEarned').onclick=()=>showDecision();$('skip').onclick=()=>endScene();
 $('camera').onclick=()=>{if(mapped||mode!=='play')return;fp=!fp;$('camera').textContent=fp?'1ST':'3RD';$('cross').hidden=!fp;tracking=false;say(fp?'First-person view.':'Behind-the-character view.',1.8)};
 $('listen').onclick=activate;$('jump').addEventListener('pointerdown',e=>{if(e.button===0)jump()});$('jump').addEventListener('click',e=>{if(e.detail===0)jump()});
 $('decision').querySelectorAll('[data-choice]').forEach(b=>b.onclick=()=>{
   if(!resolve(quest,b.dataset.choice))return;
   record={...record,choice:quest.choice,echoes:[...quest.heard],chapter:1,filmUnlocked:true};saveRecord();
   descend(quest.choice)
 });
 const resume=$('resume');
 if(record.progress?.length||record.choice){
   resume.hidden=false;resume.textContent=record.choice?'Continue below':'Continue journey';
   resume.onclick=()=>{
    const heard=record.choice?[0,1,2]:record.progress.slice();
    launch();for(const i of heard)if(echoes[i]){interact(quest,echoes[i]);beacons[i].beam.visible=false;beacons[i].lamp.intensity=2}
    record.progress=heard;saveRecord();updateHUD();pointTo(goal());say('Your trail is still warm.',2);
    if(record.choice){interact(quest,relay);hideGame();showDecision()}
   }
 }
 let orbitAngle=0,lift=0,action=true,portrait=false,capture=false;
 function togglePhoto(){
  if(mapped)return;
  if(mode==='play'){
   clear();mode='photo';trail.visible=false;orbitAngle=hero.rotation.y+Math.PI-.28;lift=-.29;
   action=true;portrait=false;
   $('pose').textContent='Stand';$('zoom').textContent='Close up';
   $('stage').classList.add('posing');$('photo').hidden=false;$('exitPhoto').focus();
   hero.visible=true
  }else if(mode==='photo'){
   clear();mode='play';$('stage').classList.remove('posing');$('photo').hidden=true;
   cam.fov=58;cam.updateProjectionMatrix();tracking=false;activeCamera(0)
  }
 }
 $('photoBtn').onclick=$('exitPhoto').onclick=togglePhoto;
 $('pose').onclick=()=>{action=!action;$('pose').textContent=action?'Stand':'Run'};
 $('zoom').onclick=()=>{portrait=!portrait;$('zoom').textContent=portrait?'Full body':'Close up'};
 $('snap').onclick=()=>{capture=true};
 function photoCamera(){
  const aspect=cam.aspect;
  const d=3.4*Math.max(1,.86/aspect)*(portrait?.64:1);
  cam.fov=41;cam.updateProjectionMatrix();
  const y=pos.y+(portrait?1.19:.92);
  cam.position.set(pos.x+Math.sin(orbitAngle)*d,y+lift,pos.z+Math.cos(orbitAngle)*d);
  cam.lookAt(pos.x,y,pos.z)
 }
 function saveFrame(){
  capture=false;
  W.toBlob(file=>{
   if(!file){$('snap').textContent='Try again';return}
   const url=URL.createObjectURL(file),a=document.createElement('a');
   a.href=url;a.download='Spore-Run-'+Date.now()+'.png';a.click();
   setTimeout(()=>URL.revokeObjectURL(url),60000)
  },'image/png')
 }
 addEventListener('keydown',e=>{
  if(!e.repeat&&(e.code==='KeyP'||mode==='photo'&&e.code==='Escape')&&!e.ctrlKey&&!e.metaKey&&!e.altKey){
   if(mode==='photo'||mode==='play'){e.preventDefault();e.stopImmediatePropagation();togglePhoto()}
  }
 });
 const movement=new Set(['KeyW','KeyA','KeyS','KeyD','ArrowUp','ArrowRight','ArrowDown','ArrowLeft']);
 addEventListener('keydown',e=>{if(mode!=='play'||e.altKey||e.metaKey||e.ctrlKey)return;if((e.code==='KeyM'||e.code==='Escape')&&!e.repeat){map();e.preventDefault();return}if(mapped)return;if(movement.has(e.code))keys.add(e.code);else if(e.code==='Space'&&!e.repeat)jump();else if(e.code==='KeyJ'&&!e.repeat)attack();else if(e.code==='KeyE'&&!e.repeat)activate();else if(e.code==='KeyV'&&!e.repeat)$('camera').click();else return;e.preventDefault()});
 addEventListener('keyup',e=>keys.delete(e.code));addEventListener('blur',clear);document.addEventListener('visibilitychange',()=>{if(document.hidden){clear();if(mode==='play'&&!mapped)map()}old=0});
 W.addEventListener('pointerdown',e=>{if(mapped||(mode!=='play'&&mode!=='photo')||pointer||e.button!==0)return;pointer={id:e.pointerId,x:e.clientX,y:e.clientY};W.setPointerCapture(e.pointerId)});
 W.addEventListener('pointermove',e=>{if(pointer?.id!==e.pointerId)return;if(mode==='photo'){
   orbitAngle-=(e.clientX-pointer.x)*.009;lift=clamp(lift+(e.clientY-pointer.y)*.007,-.78,2.25);
   pointer.x=e.clientX;pointer.y=e.clientY;return
  }yaw-=(e.clientX-pointer.x)*.006;pitch=clamp(pitch+(e.clientY-pointer.y)*.004,-.85,.62);pointer.x=e.clientX;pointer.y=e.clientY});
 for(const n of ['pointerup','pointercancel','lostpointercapture'])W.addEventListener(n,e=>{if(pointer?.id===e.pointerId)pointer=null});
 const stick=$('stick'),knob=stick.firstElementChild;
 function shift(e){const r=stick.getBoundingClientRect(),dx=(e.clientX-r.left-r.width/2),dz=(e.clientY-r.top-r.height/2),d=Math.hypot(dx,dz),m=Math.min(1,Math.max(0,(d-5)/30));ax=d?dx/d*m:0;az=d?dz/d*m:0;knob.style.margin=(az*31)+'px 0 0 '+(ax*31)+'px'}
 stick.addEventListener('pointerdown',e=>{if(mode!=='play'||joystick!==null||e.button!==0)return;joystick=e.pointerId;stick.setPointerCapture(e.pointerId);enable();shift(e)});stick.addEventListener('pointermove',e=>{if(e.pointerId===joystick)shift(e)});
 for(const n of ['pointerup','pointercancel','lostpointercapture'])stick.addEventListener(n,e=>{if(e.pointerId===joystick){joystick=null;ax=az=0;knob.style.margin='0'}});
 function combatHUD(){
   const f=mode==='play'&&!mapped&&outdoors()?hunt.foe:null;
   const ui=$('duel'),echo=f&&combat.echo>0;
   const warning=f?.phase==='windup',late=warning&&hunt.evadeNow(pos)&&timer>=dashUntil;
   ui.hidden=!f;
   $('stage').classList.toggle('dueling',!!f);
   $('attack').classList.toggle('echo',!!echo);
   $('dash').classList.toggle('lastCall',late);
   label('attack',echo?'ECHO':'ATTACK');
   if(!f)return;
   const fill=echo?combat.echo/60:warning?Math.max(0,f.left/f.span):0;
   ui.dataset.phase=echo?'echo':late?'dodge':warning&&f.left<.51?'counter':warning?'warn':'idle';
   label('foeName',f.site.beast);
   label('foeHP',f.hp+' / '+f.max);
   label('duelHint',$('hint').textContent);
   $('health').style.transform='scaleX('+(f.hp/f.max)+')';
   $('timing').style.transform='scaleX('+fill+')';
 }
 function activeCamera(dt){
   if(outdoors()&&hunt.foe&&!fp&&!pointer&&distance(pos,hunt.foe)>.8){
    const a=(opener?-.14:Math.atan2(pos.x-hunt.foe.x,pos.z-hunt.foe.z)-.98)-yaw;
    yaw+=Math.atan2(Math.sin(a),Math.cos(a))*(1-Math.exp(-dt*4.2));pitch*=Math.exp(-dt*6)
   }
   if(active?.spec.fight&&!fp&&!pointer){
    const bossPos=active.origin,goalYaw=Math.atan2(pos.x-bossPos.x,pos.z-bossPos.z);
    const angular=goalYaw-yaw;
    yaw+=Math.atan2(Math.sin(angular),Math.cos(angular))*(1-Math.exp(-dt*9));
    pitch*=Math.exp(-dt*6)
   }
   const k=1-Math.exp(-dt*14), dx=Math.sin(yaw),dz=Math.cos(yaw);
   hero.visible=!fp;
   if(!fp&&hunt.foe){
    const f=hunt.foe,span=distance(pos,f);
    const r=Math.max(4.05+span*.24,(span+2.6)/Math.max(.32,cam.aspect*1.03));
    const ground=terrain(f.x,f.z);
    look.set((pos.x+f.x)*.5,ground+1.08+Math.max(0,pos.y-ground)*.3+pitch*2,(pos.z+f.z)*.5);
    view.set(look.x+dx*r,ground+2.72+r*.12,look.z+dz*r);
    if(!tracking)cam.position.copy(view);else cam.position.lerp(view,k);
    tracking=true;cam.lookAt(look);return
   }
   const d=fp?0:active?.spec.fight?5.6:depth?3.65:cam.aspect<.8?5.95:4.95, h=fp?1.45:hunt.foe?4.28:active?.spec.fight?3.7:depth?2.94:2.68;
   view.set(pos.x+dx*d,pos.y+h,pos.z+dz*d);if(!tracking||near(cam.position,view))cam.position.copy(view);else cam.position.lerp(view,k);tracking=true;
   look.set(pos.x-dx*(fp?8:.74),pos.y+(fp?1.45+8*Math.tan(pitch):1.17+2.5*pitch),pos.z-dz*(fp?8:.74));cam.lookAt(look)
 }
 function worldStep(dt,t){
   if(combat.stop>0){swing(dt);return}
   if(opener&&!readyFight&&(keys.size||ax||az||velocity.y>0||dashed))readyFight=true;
   swing(dt);
   if(mode!=='play')return;
   let x=ax+Number(keys.has('KeyD')||keys.has('ArrowRight'))-Number(keys.has('KeyA')||keys.has('ArrowLeft'));
   let z=az+Number(keys.has('KeyS')||keys.has('ArrowDown'))-Number(keys.has('KeyW')||keys.has('ArrowUp'));
   const magnitude=Math.hypot(x,z);if(magnitude>1){x/=magnitude;z/=magnitude}
   const angle=yaw,cos=Math.cos(angle),sin=Math.sin(angle),k=1-Math.exp(-dt*14);
   delta.set(x*cos+z*sin,0,z*cos-x*sin).multiplyScalar(t<boost&&!active?9.25:5.85);velocity.x+=(delta.x-velocity.x)*k;velocity.z+=(delta.z-velocity.z)*k;
   if(evade>0&&active?.spec.fight){
    sidestep(pos,active.origin,evadeSide,Math.min(evade,dt));
    velocity.x=velocity.z=0;evade=Math.max(0,evade-dt)
   }
   pos.x=clamp(pos.x+velocity.x*dt,-23,23);pos.z=clamp(pos.z+velocity.z*dt,-29,18);velocity.y-=15.7*dt;pos.y+=velocity.y*dt;
   if(active?.spec.fight){
    const a=active.origin,d=distance(pos,a);
    const r=clamp(d,2.1,6.75);
    if(d!==r){pos.x=a.x+(pos.x-a.x)*r/(d||1);pos.z=a.z+(d?(pos.z-a.z)*r/d:r)}
   }
   if(opener){
    const s=sites[0],r=distance(pos,s);
    if(r>5){pos.x=s.x+(pos.x-s.x)*5/r;pos.z=s.z+(pos.z-s.z)*5/r}
   }
   if(depth){const r=Math.hypot(pos.x,pos.z);if(r>8.45){pos.x*=8.45/r;pos.z*=8.45/r}}
   else if(pos.x>-17.2&&pos.x< -10.8&&pos.z>14.17)pos.z=14.17;
   const floor=terrain(pos.x,pos.z);if(pos.y<=floor){pos.y=floor;velocity.y=0;extra=false}
   const motion=Math.hypot(velocity.x,velocity.z);movingArt=evade>0?9:motion;artistGrounded=pos.y-floor<.12;
   if(!combat.move&&motion>.15){const a=Math.atan2(-velocity.x,-velocity.z),dif=Math.atan2(Math.sin(a-hero.rotation.y),Math.cos(a-hero.rotation.y));hero.rotation.y+=dif*k}
   hero.position.copy(pos);adventure(dt,t);if(mode==='play'){
    activeCamera(dt);
    if(kick>.001){cam.position.y+=kick*Math.sin(timer*106);cam.position.x+=kick*Math.cos(timer*89);kick*=Math.exp(-dt*21)}
   }
 }
 function cinema(t){
   const sh=sampleSequence(sceneKind,t,reduced);if(!sh){endScene(sceneKind==='opening');return}
   sceneShot=sh;const {key,i,k,u}=sh,blend=(a,b)=>a+(b-a)*k;
   if(subtitle!==i){subtitle=i;$('shot').textContent=sh.label;$('subtitle').textContent=sh.text}
   if(cam.fov!==sh.fov){cam.fov=sh.fov;cam.updateProjectionMatrix()}
   const ey=sh.eye.slice(),aim=sh.target.slice();
   if(key==='handoff'){const h=height(start.x,start.z);ey[1]+=h;aim[1]+=h;}
   if(key==='valve'){ey[1]+=pipeY;aim[1]+=pipeY;}
   cam.position.set(...ey);target.set(...aim);
   if(cam.aspect<.7&&key!=='handoff'){cam.fov=Math.min(76,sh.fov+9);cam.updateProjectionMatrix()}
   cam.lookAt(target);
   $('sceneFade').style.opacity=sh.black;
   hero.visible=true;hero.rotation.y=0;movingArt=0;artistGrounded=true;
   if(key==='farm'||key==='valve'){hero.position.set(-10.47,height(-10.47,12.02),12.02);hero.visible=key==='farm';}
   if(key==='handoff'){const z=blend(15.1,start.z);hero.position.set(start.x,height(start.x,z),z);movingArt=(u>.89||reduced)?0:2.05;}
   if(key==='relay'||key==='pulse'){const z=key==='relay'?blend(-18.2,-20): -20.1;hero.position.set(2,height(2,z),z);hero.visible=key==='relay';movingArt=key==='relay'&&u<.9&&!reduced?1.7:0;pulse=key==='pulse'?1.1+1.8*Math.sin(u*8)**2: .4+.4*k;}
   if(key==='hidden'){hero.position.set(1.85,-63.98,4.86);pulse=3;nodeGlow.scale.setScalar(7.1+2.2*Math.sin(k*2.3));}
 }
 
 const draw=portraitLens(render,S,cam,hero,[dust,cDust]);
 function loop(ms){
   const msDelta=old?ms-old:0;old=ms;frame++;
   const inMotion=mode!=='photo'&&mode!=='film'&&!mapped&&!document.hidden;
   if(inMotion&&msDelta)gpuBudget.sample(msDelta);
   const dt=inMotion?clamp(msDelta/1000,0,mode==='orchard'?.24:.15):0;
   const steps=Math.max(1,Math.ceil(dt*60)),stepSize=dt/steps;
   if(mode!=='play')timer+=dt;
   if(noticeUntil&&timer>noticeUntil){noticeUntil=0;$('notice').textContent=''}
   if(mode==='play'&&dt>0){
    for(let i=0;i<steps&&mode==='play';i++){
     timer+=stepSize;worldStep(stepSize,timer)
    }
   }
   combatHUD();
   wild.draw(outdoors()&&(mode==='play'||mode==='photo'),pos);
   if(mode!=='play'||hunt.time-hunt.openAt>5||mapped||hunt.foe)$('relic').hidden=true;
   const bellFrame=bells.draw(dt,timer);
   if(mode==='orchard'&&bells.paused){requestAnimationFrame(loop);return}
   if(mode==='orchard'){movingArt=bellFrame?.speed||0;flash=(bellFrame?.swing||0)*.5}
   if(mode==='reunion'){
    const a=clamp((timer-returnAt)/8,0,1),s=a*a*(3-2*a);
    hero.visible=true;hero.position.set(-.66,-64,4.8-2.6*s);hero.rotation.y=-1.5*s;
    movingArt=a<.86?1:0;artistGrounded=true;
    cam.position.set(4.8*(1-s),-60.6-2*s,7+1.5*Math.sin(s*3.14)-1.9*s);cam.lookAt(0,-63,2.2);
    if(a>=1)showEnd()
   }
   if(mode==='coda'){
    const k=reduced?1:clamp((timer-returnAt)/5,0,1),z=13,h=height(0,z);
    hero.position.set(-.57,height(-.57,z),z);hero.rotation.y=3.65;
    pip.root.position.set(.57,height(.57,z),z);pip.root.rotation.y=2.55;
    cam.position.set((1-k)*2.3,h+1.24+(1-k)*.8,z+Math.max(3.6,2.8/cam.aspect)+(1-k)*1.4);
    cam.lookAt(0,h+.91,z);
    const a=lastNote?1-clamp((replyAt-timer)/(lastNote===3?4.6:.38),0,1):1;
    pulseRing.visible=a<1;pulseRing.position.set(0,h+.12,z);pulseRing.scale.setScalar(.4+a*6);pulseRing.material.opacity=1-a;
    if(lastNote===3&&replyAt-timer<2.25&&!answered){
     answered=true;sound([784],.17);label('subtitle','Pip · “Listen. We only sang three.”   A fourth note rises from the well.')
    }
    if(lastNote===3&&timer>=replyAt)closeCoda();
   }
   if(mode==='photo')photoCamera();
   if(mode==='title'){
      hero.visible=true;hero.position.copy(pos);movingArt=0;artistGrounded=true;
      hero.rotation.y=3.48;cam.position.set(.32+(reduced?0:Math.sin(timer*.38)*.22),pos.y+.78,pos.z+(cam.aspect>1?3.07:Math.max(3.95,2.04/cam.aspect)));
      cam.lookAt(cam.aspect>1?-1.14:0,pos.y+(cam.aspect>1?1.03:.08),pos.z)
   }
   if(mode==='scene')cinema(Math.max(0,(ms-seenAt)/1000));
   if(mapped&&atlas.naturalWidth){
    ink.clearRect(0,0,112,112);SporeSprite.draw(ink,atlas,reduced?0:Math.floor(timer*30)%24,0,0,112)
   }
   if(mode==='film'||mapped||document.hidden){requestAnimationFrame(loop);return;}
   const below=(mode==='scene'&&sceneShot?.key==='hidden')||mode==='decision'||depth;underground.visible=cDust.visible=below;undergroundLights.forEach(l=>l.visible=below);
   if(below){cam.far=85;S.fog.color.set(0x102d35);S.fog.density=.027;sky.visible=false;S.background=new T.Color(0x10212c)}
   else{cam.far=140;S.fog.color.set(0xffb88a);S.fog.density=.017;sky.visible=true;S.background=null}
   if(frame%16===0||below!==!!cam.userData.below){cam.userData.below=below;cam.updateProjectionMatrix()}
   if(mode==='orchard'){
    hemi.intensity=1.46;sun.intensity=2.2;S.fog.color.set(0xa57592);S.fog.density=.028
   }else{hemi.intensity=1.55;sun.intensity=3.68}
   lamp.intensity=mode==='scene'&&sceneShot?.key==='valve'?17*(.38+.62*(1-sceneShot.k)):17;
   sky.material.uniforms.grade.value=mode==='orchard'?.58:mode==='scene'&&['farm','valve'].includes(sceneShot?.key)?.72:1;
   const heroShot=mode==='photo'||mode==='title';
   const punch=mode==='play'?poseOf(combat):null;
   fx.draw(dt,hero,punch,reduced);
   $('combo').hidden=mode!=='play'||mapped||timer>=comboUntil;
   heroRig.pose(mode==='photo'?0:dt,timer,heroShot?0:movingArt,heroShot?false:!artistGrounded,heroShot?0:flash*2,mode==='photo'?action:mode==='title'&&!reduced,punch);
   if(mode==='photo')hero.position.y=pos.y+(action?.052:0);
   if(mode==='title'&&!reduced)hero.position.y=pos.y+.05+.014*Math.sin(timer*3);
   pip.root.visible=!opener&&(mode==='coda'||mode==='play'||mode==='reunion'||mode==='complete');
   if(pip.root.visible){
    if(mode==='coda'){pip.root.position.y+=.045*Math.sin(timer*4)}else if(mode==='reunion'||mode==='complete'){pip.root.position.set(.6,-64,2.15);pip.root.rotation.y=1.5}
    else if(depth||quest.heard.has(1)){
      const x=pos.x+1.23*Math.cos(yaw)+.4*Math.sin(yaw),z=pos.z-1.23*Math.sin(yaw)+.4*Math.cos(yaw);
      if(Math.abs(pip.root.position.y-pos.y)>10)pip.root.position.set(x,terrain(x,z),z);
      pip.root.position.lerp(v(x,terrain(x,z),z),1-Math.exp(-dt*3.5));pip.root.rotation.y=hero.rotation.y
    }else{pip.root.position.set(10.75,height(10.75,-4.3)+.22,-4.3);pip.root.rotation.y=Math.atan2(10.75-pos.x,-4.3-pos.z)}
    pip.pose(dt,timer+.8,quest.heard.has(1)&&mode==='play'?movingArt:0,false,mode==='reunion'?.8:0)
   }
   for(let i=0;i<beacons.length;i++){const b=beacons[i];b.gem.rotation.y=timer*.85+i;b.gem.position.y=1.32+Math.sin(timer*2+i)*.17;b.bloom.position.y=b.gem.position.y;b.bloom.material.opacity=quest.heard.has(i)?.13:.31+Math.sin(timer*3+i)*.075;b.r.scale.setScalar(.63+Math.sin(timer*3+i)*.09)}
   relayHalo.material.opacity=.26+(mode==='scene'?Math.min(.47,pulse*.14):0);
   nodeGlow.material.opacity=.32+Math.sin(timer*2)*.14;
   const hx=hero.position.x,hz=hero.position.z;
   avatarShadow.position.set(hx,mode==='orchard'?1.18:below?-63.96:height(hx,hz)+.045,hz);
   avatarShadow.material.opacity=.72*(1-Math.min(.8,Math.max(0,hero.position.y-avatarShadow.position.y)*.42));avatarShadow.visible=hero.visible;
   drift.value=reduced?0:timer;scalePx.value=render.domElement.height;
   seam.emissiveIntensity=.43+(mode==='scene'?pulse:.1+quest.heard.size*.062);gateLight.intensity=7+(mode==='scene'?pulse*31:quest.heard.size*4);
   network.visible=orbit.visible=nodeGlow.visible=!(depth&&active?.spec.fight);
   vault.rotation.y=timer*.45;network.rotation.y=timer*.21;orbit.rotation.z=timer*.42;cDust.rotation.y=timer*.035;
   sky.position.copy(cam.position);
   if(sun.castShadow){
    // Track a compact patch of ground in quantized increments.
    const x=Math.round(hero.position.x*8)/8,z=Math.round(hero.position.z*8)/8,y=below?-64:0;
    sun.target.position.set(x,y,z);sun.position.set(x-32,39+y,z-28)
   }
   paint(cam,hero.position,below,mode==='orchard',mode==='play'&&outdoors()?hunt.goal:null);
   if(mode!=='photo')footsteps(dt,mode==='title'?pos:hero.position,mode==='title'?3:movingArt,artistGrounded,below,(mode==='play'&&!fp||mode==='title')&&!reduced);
   draw(heroShot,below);if(capture&&mode==='photo')saveFrame();requestAnimationFrame(loop)
 }
 try{silenced=JSON.parse(localStorage.getItem('trial-muted')??localStorage.getItem('trial-run-1'))===true||(!localStorage.getItem('trial-muted')&&!!JSON.parse(localStorage.getItem('trial-run-1'))?.mute)}catch{}
 setSound();
 addEventListener('pointerdown',enable,{once:true});addEventListener('keydown',enable,{once:true});
 $('start').disabled=false;$('watch').hidden=!hasChapterFilm(record);$('start').textContent='Begin Chapter 1';requestAnimationFrame(loop);
 exitMode('ready');
 if(location.hash==='#encore'){
  let earned=false;try{earned=Number(localStorage.getItem('trial-rush-best'))>0}catch{}
  if(earned){hideGame();coda()}else exitMode('home')
 }
 if(opener){
  mode='play';$('overlay').hidden=true;quest=createQuest();updateHUD();
  label('mapBtn','Pause');focusHunt(0,true)
 }
 if(location.hash==='#boss')race(false);
 if(['#orchard','#wild'].includes(location.hash)){
  if(!record.choice){
   if(!resume.hidden)resume.click();
   else launch();
  }else{
   mode='play';$('overlay').hidden=true;quest=createQuest();
   for(const e of echoes)interact(quest,e);
   for(const b of beacons){b.beam.visible=false;b.lamp.intensity=2}
   updateHUD()
  }
  if(location.hash==='#wild'){
   if(hunt.remaining)focusHunt(hunt.remaining.id,true);
   else{setPlay();pointTo(goal());map()}
  }else defend()
 }
 if(location.hash==='#story'||location.hash==='#fromHollow'){
  if(!resume.hidden)resume.click();
  else if(location.hash==='#fromHollow')launch();
  else $('start').click()
 }
}
