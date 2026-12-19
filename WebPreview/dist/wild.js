import * as T from './vendor/three.module.min.js';
import {Hunt,sites,gap} from './wild-rules.js?v=18';
export {sites};
const key='trial-wild-v1';
export function wildlife({scene,hero,geo,mesh,mat,height,lightHalo,map,glow,batch}){
 let saved=null;
 try{saved=JSON.parse(localStorage.getItem(key))}catch{}
 const game=new Hunt(location.hash==="#strike"?{}:saved),field=new T.Group();scene.add(field);
 const gold=mat(0xe3ac4d,.27,.58,{map,emissive:0x9b4408,emissiveIntensity:.31});
 const dark=mat(0x262139,.32,.27),wood=mat(0x643932,.75,.18,{map});
 const lamp=color=>new T.MeshBasicMaterial({color,toneMapped:false});
 const white=lamp(0xfff1be),mint=lamp(0x74ffed),orange=lamp(0xffa741);
 function group(parent,x=0,y=0,z=0){const g=new T.Group();parent.add(g);g.position.set(x,y,z);return g}
 function ball(o,m,x,y,z,a,b,c){return mesh(geo.ball,m,x,y,z,a,b,c,o)}
 function ring(o,m,x,y,z,r){const obj=mesh(geo.ring,m,x,y,z,r,r,r,o);obj.rotation.x=-Math.PI/2;return obj}
 const shade=new T.MeshBasicMaterial({alphaMap:glow,transparent:true,opacity:.76,color:0x1c0922,depthWrite:false});
 function shadow(parent,s){
  const q=mesh(new T.PlaneGeometry(s,s),shade,0,.076,0,1,1,1,parent);
  q.rotation.x=-Math.PI/2;return q
 }
 const cases=sites.map(s=>{
  const box=group(field,s.x,height(s.x,s.z)+.04,s.z),lid=group(box,0,.68,-.41);
  box.rotation.y=Math.atan2(-s.x,7-s.z);
  shadow(box,2.35);
  mesh(geo.box,wood,0,.37,0,1.37,.66,.82,box);
  mesh(geo.box,gold,0,.078,0,1.44,.11,.9,box);
  mesh(geo.box,dark,0,.15,.41,1.34,.31,.83,lid);
  for(const x of [-.49,.49]){
   mesh(geo.box,gold,x,.387,0,.12,.63,.85,box);
   mesh(geo.box,gold,x,.166,.41,.12,.34,.89,lid);
   for(const y of [.18,.55])ball(box,dark,x,y,.434,.035,.036,.021)
  }
  const lock=mesh(new T.OctahedronGeometry(.165),orange,0,.58,.47,1,1,.35,box);
  const beam=mesh(new T.CylinderGeometry(.04,.31,7,16,1,true),new T.MeshBasicMaterial({color:0xffc668,transparent:true,opacity:.24,blending:T.AdditiveBlending,depthWrite:false}),0,4.5,0,1,1,1,box);
  const gem=mesh(new T.OctahedronGeometry(.23),mint,0,1.7,0,1,1.38,1,box);
  lightHalo(0xffc861,0,.73,.44,1.8,.38,box);
  const shine=lightHalo(0x52ffcd,0,1.12,0,2.6,.55,box);
  batch(box);batch(lid);return {box,lid,lock,beam,gem,shine}
 });
 const spike=new T.ConeGeometry(.14,.53,9);
 const swarm=sites.map(s=>{
  const root=group(field),body=group(root),shell=mat(s.color,.29,.25,{map,emissive:s.color,emissiveIntensity:.24});
  const glow=lightHalo(s.color,0,.27,-.28,2.8,.54,body);shadow(root,2.2);
  ball(body,dark,0,0,0,.59,.47,.62);
  const wings=[],feet=[];
  for(const d of [-1,1]){
   ball(body,shell,.318*d,.23,-.1,.412,.48,.65).rotation.z=-d*.21;
   const eye=ball(body,white,d*.246,.035,.576,.14,.087,.071);eye.rotation.z=.34*d;
   ball(body,gold,d*.34,-.235,.49,.15,.16,.16);
   for(let i=0;i<3;i++){
    const leg=ball(body,dark,.65*d,-.26,(i-1)*.39,.325,.091,.106);
    leg.rotation.z=-d*.77;feet.push(leg)
   }
   if(s.id!==0){
    const hinge=group(body,.37*d,.43,-.2);wings.push(hinge);
    for(const j of [0,1]){
     const silk=new T.MeshStandardMaterial({color:s.id===1?0x8affff:0xffc1ff,transparent:true,opacity:.72,roughness:.19,emissive:s.color,emissiveIntensity:.65});
     ball(hinge,silk,d*(j?.46:.62),0,j?-.28:.14,j?.61:.81,.048,j?.21:.29).rotation.y=d*(j?.44:-.3)
    }
   }
   if(s.id!==1){
    mesh(spike,gold,d*.445,.24,.64,.95,1.32,.95,body).rotation.x=.83;
   }
  }
  if(s.id===2)for(let i=-2;i<=2;i++){
   const part=mesh(spike,gold,.217*i,.8-.046*i*i,-.1,1,1.47-.2*Math.abs(i),1,body);
   part.rotation.z=-i*.28
  }
  // Copper bands and hammered studs follow the shell as it tilts.
  if(s.id===0){
   for(const side of [-1,1]){
    const rib=ball(body,gold,side*.34,.244,-.106,.425,.492,.062);
    rib.rotation.z=-side*.21;
    for(let i=-1;i<=1;i++){
     const a=i*.62;
     ball(body,gold,side*(.34+.4*Math.cos(a)),.235+.46*Math.sin(a),-.103,.058,.058,.058)
    }
    ball(body,dark,side*.315,.225,-.102,.419,.485,.028).rotation.z=-side*.21
   }
  }
  const crest=ball(body,gold,0,.43,.19,.083,.21,.41);
  body.traverse(o=>{if(o.isMesh&&!o.material.transparent)o.castShadow=true});
  return {root,body,feet,wings,shell,glow,crest}
 });
 const pet=group(field);
 ball(pet,gold,0,0,0,.117,.147,.21);
 const fins=[-1,1].map(d=>{const fin=group(pet);ball(fin,mint,.21*d,.032,0,.238,.03,.13);return fin});
 lightHalo(0xffdf93,0,0,0,1.38,.68,pet);
 const halo=ring(field,mint,0,0,0,1),cue=ring(field,orange,0,0,0,1);
 const danger=new T.MeshBasicMaterial({color:0xff412a,transparent:true,depthWrite:false,side:T.DoubleSide,opacity:.5});
 const stamp=mesh(new T.CircleGeometry(1,44),danger,0,0,0,1,1,1,field);stamp.rotation.x=-Math.PI/2;
 // Set the blast perimeter on the actual slope and keep the bright rim
 // visible even on a ridge. Reuse both buffers across all bomb attacks.
 const footprint=new T.RingGeometry(.002,1,56,4);
 const rim=new T.RingGeometry(.955,1,56);
 const outline=mesh(rim,orange,0,0,0,1,1,1,field);
 outline.frustumCulled=stamp.frustumCulled=false;
 stamp.geometry.dispose();stamp.geometry=footprint;stamp.rotation.x=0;
 let lastMark;
 function fitMark(mark){
  if(mark===lastMark)return;
  lastMark=mark;
  for(const geo of [footprint,rim]){
   const {position,uv}=geo.attributes;
   for(let i=0;i<position.count;i++){
    const x=mark.x+(uv.getX(i)-.5)*3.7,z=mark.z-(uv.getY(i)-.5)*3.7;
    position.setXYZ(i,x,height(x,z)+(geo===rim?.12:.082),z)
   }
   position.needsUpdate=true
  }
 }
 const ramp=new T.PlaneGeometry(1,1,1,22),path=mesh(ramp,danger,0,0,0,1,1,1,field);
 path.frustumCulled=false;
 const wave=ring(field,new T.MeshBasicMaterial({color:0x75ffed,transparent:true,depthWrite:false}),0,0,0,1);
 const motes=new T.InstancedMesh(new T.OctahedronGeometry(.066),white,36),tmp=new T.Object3D();
 motes.frustumCulled=false;field.add(motes);
 function draw(show,p){
  field.visible=show;if(!show)return;
  const g=game,f=g.foe,t=g.time;
  for(const a of g.actors){
   const i=a.site.id,{box,lid,beam,lock,gem,shine}=cases[i],free=g.free(i),claimed=g.has(i);
   box.visible=!g.opener&&gap(p,a.site)<36;
   const reveal=g.opened===i?T.MathUtils.smoothstep(t-g.openAt,0,.62):1;
   lid.rotation.x=claimed?-1.68*reveal:0;
   lock.visible=!claimed;lock.material=free?mint:orange;
   beam.visible=!claimed;shine.visible=free;
   gem.visible=free&&(!claimed||reveal<1);gem.rotation.y=t*2;
   gem.position.y=1.48+.18*Math.sin(t*3)+Number(claimed)*reveal;
   const {root,body,feet,wings,glow,crest,shell}=swarm[i];
   root.visible=!free&&gap(a,p)<24;if(!root.visible)continue;
   const charging=a.phase==='windup',near=charging&&a.left<.51;
   root.position.set(a.x,height(a.x,a.z),a.z);root.rotation.y=a.angle;
   if(a.kickUntil>t){
    const k=(a.kickUntil-t)/.23;
    root.position.x+=a.kickX*k;root.position.z+=a.kickZ*k;
    root.position.y+=.38*Math.sin(k*Math.PI)
   }
   body.position.y=(i===1?1.21:.68)+.095*Math.sin(t*6+i)-(charging?.15:0);
   body.rotation.x=charging?-.28:a.phase==='rush'?.26:.045*Math.cos(t*6);
   body.rotation.z=a.flash>t?.21*Math.sin(t*41):.052*Math.sin(t*3);
   shell.emissiveIntensity=a.flash>t?2:charging?1:.24;crest.material=near?mint:gold;
   glow.material.opacity=charging?.84:.26;
   feet.forEach((leg,n)=>leg.rotation.y=.46*Math.sin(t*14+2*n));
   wings.forEach((w,n)=>w.rotation.z=(n?1:-1)*(.38+.54*Math.sin(19*t)))
  }
  pet.visible=g.has(2);
  if(pet.visible){
   pet.position.set(p.x+Math.sin(t*1.9)*1.25,p.y+1.93+.22*Math.sin(t*3),p.z+Math.cos(t*1.9)*1.25);
   fins.forEach((w,i)=>w.rotation.z=(i?1:-1)*Math.sin(t*23))
  }
  halo.visible=!!f;cue.visible=stamp.visible=outline.visible=path.visible=false;
  if(f){
   halo.position.set(f.x,height(f.x,f.z)+.21,f.z);halo.scale.setScalar(1.01);
   halo.material=gap(p,f)<=g.reach&&!g.armored?mint:orange;
   if(f.phase==='windup'){
    const k=1-f.left/f.span;
    danger.opacity=.19+.38*k;
    cue.visible=true;cue.material=f.left<.51?mint:orange;
    if(f.bomb){
     fitMark(f.mark);
     stamp.visible=outline.visible=true;
     outline.material=f.left<=.25?mint:orange;
     cue.position.set(f.mark.x,height(f.mark.x,f.mark.z)+.19,f.mark.z);
     cue.scale.setScalar(1.85*k)
    }else{
     path.visible=true;const v=ramp.attributes.position;
     for(let j=0;j<v.count;j++){
      const n=(j>>1)*f.run/22,side=j%2?1.04:-1.04;
      const x=f.x+f.dx*n+f.dz*side,z=f.z+f.dz*n-f.dx*side;
      v.setXYZ(j,x,height(x,z)+.115,z)
     }
     v.needsUpdate=true;cue.position.copy(halo.position);cue.position.y+=.05;cue.scale.setScalar(1.8-k*.88)
    }
   }
  }
  const u=(t-g.burst)/.46;
  wave.visible=u<1;
  if(wave.visible){
   wave.position.set(p.x,p.y+.62,p.z);wave.scale.setScalar(.32+u*g.reach);wave.material.opacity=1-u
  }
  const v=(t-g.openAt)/1.55;
  motes.visible=v<1;
  if(motes.visible){
   const s=sites[g.opened];
   for(let i=0;i<36;i++){
    const a=i*2.4,r=v*2.3;
    tmp.position.set(s.x+r*Math.sin(a),height(s.x,s.z)+.8+v*(7+1.9*Math.sin(i)-7*v),s.z+r*Math.cos(a));
    tmp.scale.setScalar(1-v*.87);tmp.updateMatrix();motes.setMatrixAt(i,tmp.matrix)
   }
   motes.instanceMatrix.needsUpdate=true
  }
 }
 return {game,draw,save(){try{localStorage.setItem(key,JSON.stringify(game.data));return true}catch{return false}}}
}
