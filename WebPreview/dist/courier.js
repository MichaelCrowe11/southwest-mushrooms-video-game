import {capSkin} from './sunrise.js';
import * as T from './vendor/three.module.min.js';

const PI=Math.PI, TAU=PI*2,{sin,cos}=Math;
const ball=new T.SphereGeometry(1,24,16), box=new T.BoxGeometry();
let swatches;
function materials(){
 if(swatches)return swatches;
 const sheet=new T.TextureLoader().load('materials/trail.webp',()=>{
   for(const t of swatches)t.needsUpdate=true
 });
 sheet.colorSpace=T.SRGBColorSpace;
 swatches=[[0,.5],[.5,.5],[0,0],[.5,0]].map(([x,y])=>{
   const t=new T.Texture();t.source=sheet.source;t.colorSpace=sheet.colorSpace;t.offset.set(x+.009,y+.009);t.repeat.set(.482,.482);t.anisotropy=4;return t
 });
 return swatches
}
function grid(w,h,build){
 const g=new T.PlaneGeometry(1,1,w,h),p=g.attributes.position,uv=g.attributes.uv,colors=[];
 for(let i=0;i<p.count;i++){
  const u=uv.getX(i),v=uv.getY(i);
  const [x,y,z,r=1,b=1,c=1,s=u,t=v]=build(u,v);
  p.setXYZ(i,x,y,z);uv.setXY(i,s,t);colors.push(r,b,c)
 }
 g.setAttribute('color',new T.Float32BufferAttribute(colors,3));g.computeVertexNormals();return g
}
// Rounded, slightly lobed outer lip. The lamellae run to the same rim.
function brim(a){return .032*sin(3*a+.4)+.017*sin(7*a)+.008*cos(15*a)}
function radius(a){return .834+.013*sin(7*a)+.012*cos(a*3)}
const dome=grid(100,32,(u,v)=>{
 const a=u*TAU,k=(1-v)*1.75,r=sin(k)*radius(a),s=.48*(1-v);
 return [r*sin(a),.453*cos(k)+brim(a)*sin(k)+.06,r*cos(a),1,1,1,.5+s*sin(a),.5+s*cos(a)]
});
const flutes=grid(84*6,14,(u,v)=>{
 const a=u*TAU,f=v*(1-v)*4;
 const ridge=(.5+.5*cos(84*a+.32*sin(32*a)*f))**2;
 const r=.251+(radius(a)*.985-.251)*v;
 const y=.023-.036*v+.063*sin(v*PI)-(.037+.063*ridge)*f-.071*(1-v)**6+brim(a)*v;
 const c=.34+.66*ridge;
 return [r*sin(a),y,r*cos(a),c,c*(.77+.23*v),c*(.5+.5*v)]
});
const face=grid(96,52,(u,v)=>{
 const a=(u-.5)*TAU,b=(v-.5)*PI,y=.359*sin(b);
 const w=cos(b)*(1-.16*sin(b)),x=.39*sin(a)*w,z=-.355*cos(a)*w;
 const blush=z<0?Math.exp(-(((Math.abs(x)-.249)/.088)**2+((y+.036)/.055)**2)):0;
 return [x,y,z,1,1-.77*blush,1-.64*blush,u,v]
});
const smile=grid(50,30,(u,v)=>{
 const x=(u-.5)*.207,h=Math.sqrt(1-(u*2-1)**2);
 const y=-.049+.013*(2*u-1)**2-.141*(1-v)*h+.015*v*h;
 const edge=.242+.18*Math.cos(x*28);
 const pink=T.MathUtils.smoothstep(edge-v,0,.06);
 const w=Math.sqrt(1-(y/.359)**2)*(1-.16*y/.359);
 const z=-.355*Math.sqrt(w*w-(x/.39)**2);
 return [x,y,z-.009,.085+.83*pink,.005+.113*pink,.011+.128*pink]
});
function ribbon(side){
 return grid(24,6,(u,v)=>{
  const width=.093*(1-.33*u)*(2*v-1);
  return [.05+u*(side===1?.61:.47),width+.046*sin(9*u)+side*.092*u,.745*u+width*sin(7*u)-.08*u**10*(2*v-1)**2]
 })
}
function rim(shader){
 shader.fragmentShader=shader.fragmentShader.replace('#include <opaque_fragment>',`
   float grazing = pow(1.0-abs(dot(normal, normalize(vViewPosition))), 3.0);
   float rimDirection = smoothstep(-.2,.86,normal.x+.54*normal.y);
   outgoingLight += vec3(1.,.46,.12)*grazing*(.14+rimDirection*.79);
   #include <opaque_fragment>`)
}
// Local -Z faces forward. The three moving joints use independent gait phases.
export function courier({cloth},scout=false){
 const root=new T.Group();
 const group=(p,x=0,y=0,z=0)=>{const g=new T.Group();p.add(g);g.position.set(x,y,z);return g};
 const torso=group(root,0,.585),head=group(torso,0,.48,-.02);
 const [chestnut,leather,weave,stem]=materials();
 const mat=(color,extra={})=>{
  const m=new T.MeshStandardMaterial({color,roughness:.68,...extra});m.onBeforeCompile=rim;return m
 };
 const skin=mat(0xfff8ee,{map:stem,emissive:0x351708,roughness:.84});
 const cheek=skin.clone();cheek.vertexColors=true;cheek.side=T.DoubleSide;cheek.onBeforeCompile=rim;
 const coat=mat(scout?0xff9631:0xffffff,{map:scout?cloth:weave,emissive:scout?0x50200c:0x002222,side:T.DoubleSide});
 const hide=mat(0xc59985,{map:leather,roughness:.53}),bag=mat(0xffdfb9,{map:leather}),dark=mat(0x321816),trim=mat(0xffb859,{metalness:.46,roughness:.31});
 const stitch=mat(0xffd68a),eye=mat(0x20100f,{roughness:.14}),iris=mat(0x723710,{roughness:.25}),spark=new T.MeshBasicMaterial({color:0xfffbea});
 function blob(p,m,x,y,z,a=1,b=1,c=1,geo=ball){
  const o=new T.Mesh(geo,m);o.position.set(x,y,z);o.scale.set(a,b,c);o.castShadow=true;p.add(o);return o
 }
 function line(p,m,pts,r){
  const path=new T.CatmullRomCurve3(pts.map(a=>new T.Vector3(...a)));
  return blob(p,m,0,0,0,1,1,1,new T.TubeGeometry(path,16,r,7))
 }
 blob(torso,skin,0,-.012,0,.343,.35,.295);
 blob(torso,coat,0,.17,0,.367,.101,.335).rotation.z=.1;
 blob(torso,coat,0,.212,0,.363,.092,.326).rotation.z=-.13;
 blob(torso,coat,-.043,.16,-.324,.084,.067,.064).rotation.z=.43;
 for(const j of [-1,1]){
  blob(torso,coat,j*.088-.043,.078,-.322,.052,.127,.019).rotation.z=j*.77;
  line(torso,bag,[[.179*j,.165,.365],[.29*j,.22,.064],[.271*j,.117,-.202],[.217*j,-.135,-.207]],.041);
  const buckle=blob(torso,trim,.274*j,.062,-.243,.093,.082,.03,box);buckle.rotation.y=-j*.67;
  blob(torso,hide,.282*j,.062,-.257,.066,.053,.018,box).rotation.y=-j*.67
 }
 const scarf=group(torso,.254,.204,.148);
 const fabric=coat.clone(),flutter={value:0},flow={value:0};
 fabric.customProgramCacheKey=()=>'runner-streamers-17';
 fabric.onBeforeCompile=shader=>{
  rim(shader);
  shader.uniforms.flutter=flutter;shader.uniforms.flow=flow;
  shader.vertexShader='uniform float flutter,flow;\n'+shader.vertexShader.replace('#include <begin_vertex>',`
   #include <begin_vertex>
   float weight=uv.x*uv.x;
   transformed.y+=sin(uv.x*7.-flutter)*(.044+.072*flow)*weight;
   transformed.x+=cos(uv.x*5.-flutter*.7)*.078*weight;
  `)
 };
 for(const j of [-1,1])blob(scarf,fabric,0,0,0,1,1,1,ribbon(j));
 blob(head,cheek,0,0,0,1,1,1,face);
 const mouth=blob(head,new T.MeshBasicMaterial({vertexColors:true,side:T.DoubleSide}),0,0,0,1,1,1,smile);
 const eyes=[];
 for(const j of [-1,1]){
  const e=group(head,.157*j,.046,-.316);e.rotation.y=-j*.435;eyes.push(e);
  blob(e,iris,0,0,.002,.048,.078,.032);
  blob(e,eye,0,.011,-.009,.044,.068,.029);
  blob(e,spark,-.014,.036,-.035,.013,.014,.007);
  blob(e,spark,.018,-.02,-.034,.005,.005,.004)
 }
 const hat=group(head,0,.231,0);hat.rotation.z=scout?.14:-.057;
 const capMap=scout?capSkin(true):chestnut;
 const cap=mat(0xffffff,{map:capMap,bumpMap:capMap,bumpScale:.005,roughness:.38,emissive:scout?0x092149:0x270d03,side:T.DoubleSide});
 blob(hat,cap,0,0,0,1,1,1,dome);
 blob(hat,mat(0xffbc67,{side:T.DoubleSide,vertexColors:true,emissive:0x50220a}),0,0,0,1,1,1,flutes);
 if(scout)for(let j=0;j<3;j++)blob(hat,coat,.3+.115*j,.43-.045*j,0,.083,.17,.055).rotation.z=-.45*j;
 const pack=group(torso,0,-.009,.329);
 blob(pack,hide,0,0,0,.276,.245,.152);
 blob(pack,bag,0,.023,.031,.445,.32,.218,box);
 blob(pack,hide,0,.123,.089,.263,.131,.115);
 for(const j of [-1,1]){
   blob(pack,hide,.134*j,.04,.171,.058,.295,.054,box);
   blob(pack,trim,.134*j,.016,.201,.08,.074,.026,box);
   blob(pack,dark,.134*j,.016,.216,.05,.043,.015,box)
 }
 blob(pack,trim,0,.088,.201,.038,.038,.012);
 const stitches=new T.InstancedMesh(new T.SphereGeometry(1,7,4),stitch,19),dummy=new T.Object3D();
 for(let i=0;i<19;i++){
   const x=(i-9)*.022;
   dummy.position.set(x,.067+1.22*x*x,.098+.111*Math.sqrt(1-(x/.263)**2-((-.056+1.22*x*x)/.131)**2));
   dummy.scale.set(.007,.0035,.003);dummy.updateMatrix();stitches.setMatrixAt(i,dummy.matrix)
 }
 pack.add(stitches);
 // The harvest pouch hangs on the runner’s right strap.
 const pouch=group(torso,.285,-.077,-.198);
 pouch.rotation.y=-.71;pouch.rotation.z=-.14;
 blob(pouch,bag,0,0,0,.134,.137,.072);
 blob(pouch,hide,0,.059,-.023,.135,.078,.071);
 blob(pouch,bag,0,.039,-.089,.028,.065,.016);
 blob(pouch,trim,0,.014,-.103,.023,.023,.012);
 blob(pouch,stitch,-.036,.139,.013,.06,.044,.031,box).rotation.z=-.2;
 const limbs=[-1,1].map(j=>{
   const leg=group(root,j*.16,.36,0),arm=group(torso,j*.302,.095,0);
   blob(leg,skin,0,-.096,0,.098,.151,.104);
   blob(leg,hide,0,-.222,-.046,.151,.132,.204);
   blob(leg,dark,0,-.307,-.046,.152,.05,.204);
   const treads=new T.InstancedMesh(box,hide,6);
   for(let i=0;i<6;i++){
     const a=(i-2.5)/3.2;
     dummy.position.set(0,-.309-.05*Math.sqrt(1-a*a),-.046+a*.195);
     dummy.scale.set(.245*Math.sqrt(1-a*a),.014,.038);
     dummy.rotation.x=.21*a;dummy.updateMatrix();treads.setMatrixAt(i,dummy.matrix)
   }
   leg.add(treads);
   blob(leg,bag,0,-.156,0,.148,.052,.146);
   blob(leg,trim,.122*j,-.167,-.079,.043,.061,.067,box).rotation.y=.6*j;
   blob(arm,skin,j*.05,-.116,0,.09,.18,.095);
   blob(arm,hide,j*.081,-.287,-.051,.119,.124,.132);
   blob(arm,bag,j*.069,-.21,0,.122,.052,.125);
   blob(arm,hide,j*.011,-.29,-.123,.059,.064,.078);
   for(let i=-1;i<2;i++)blob(arm,hide,j*.097+i*.054,-.327,-.122,.041,.068,.056);
   return {leg,arm,j}
 });
 const lamp=blob(torso,mat(0xffcc62,{emissive:0xf7851b,emissiveIntensity:1.9}),-.278,-.07,.32,.058,.084,.06);
 let stride=0;
 function pose(dt,t,speed,inAir,wave=0,photo=false,strike=null){
  const run=photo?1:Math.min(1,speed/5.85);stride+=dt*speed*2.42;
  const phase=photo?1.16:stride,beat=sin(phase);
  torso.position.y=.582+.014*sin(t*3)+.064*Math.abs(beat)*run;
  torso.rotation.x=-.16*run;torso.rotation.y=.144*beat*run;torso.rotation.z=.05*cos(phase)*run;
  head.rotation.x=.115*run+.024*cos(t*3);head.rotation.y=.11*sin(t*1.25)*(1-run)-.09*beat*run;
  head.rotation.z=.046*cos(phase)*run;
  hat.rotation.x=.154+.034*beat*run+.026*sin(t*2.4);
  mouth.scale.y=1+.018*sin(t*4);
  for(const e of eyes)e.scale.y=photo?1:1-.94*Math.pow(Math.max(0,cos(t*1.75)),250);
  for(const {leg,arm,j} of limbs){
    leg.rotation.x=inAir&&!photo?j*.74:1.08*beat*run*j;
    arm.rotation.x=inAir&&!photo?.64:-j*1.25*beat*run+.115;
    arm.rotation.z=j*(inAir&&!photo?1.15:.26+run*.45+wave*1.83)
  }
  if(strike){
   const {m,u,wind,drive,turn}=strike,side=m===2?-1:1,spin=m===3,slam=m===5;
   if(m===6)torso.rotation.z+=Math.PI*2*turn;
   torso.rotation.y+=spin?Math.PI*2*turn:side*(drive*.94-wind*.47);
   torso.rotation.x+=slam?wind*.64-drive*.91:wind*.21-drive*(m===6?1.02:m===4?.8:.41);
   torso.position.y+=spin?.23*Math.sin(u*Math.PI):slam?-.21*drive:-.08*wind;
   hat.rotation.x+=drive*.29-wind*.18;
   head.rotation.z+=side*(wind*.22-drive*.26);
   for(const {arm,leg,j} of limbs){
    const lead=j===side||m===6;
    arm.rotation.x+=spin?0:slam?wind*2.5+drive*.38:lead?1.72*drive-.8*wind:.85*wind-.89*drive;
    arm.rotation.z+=j*(spin?1.3*Math.sin(Math.PI*u):.55*wind+.29*drive);
    leg.rotation.x+=j*(spin?1.4*Math.sin(Math.PI*u):slam?.7*wind:side*(drive*.74-.31*wind))
   }
  }
  pouch.rotation.x=.13*run*cos(phase*2);
  pack.rotation.x=.12*run*cos(phase*2);
  lamp.material.emissiveIntensity=1.65+sin(5*t)*.4+wave*3;
  flutter.value=6*t+stride*.45;flow.value=run;
  scarf.rotation.x=.72*(1-run)+.13*sin(t*8)-.09;
  scarf.rotation.y=.19*cos(t*5)+.15
 }
 return {root,pose,capMap}
}
