import * as T from './vendor/three.module.min.js';
import {contact,length} from './strike.js?v=18';
export const moves=['','Jab','Cross','Cap spin','Dash hook','Spore slam','Echo Break'];
export function poseOf(s){
 const m=s.move;
 if(!m)return null;
 const f=s.age/contact[m],u=s.age/length[m],k=Math.min(1,f),tail=Math.max(0,(s.age-contact[m])/(length[m]-contact[m]));
 return {m,u,f,drive:k*k*(1-tail)**2,wind:Math.sin(Math.PI*k),turn:1-(1-u)**3}
}
export function effects(scene){
 const group=new T.Group();scene.add(group);
 const light=new T.MeshBasicMaterial({color:0xffed99,side:T.DoubleSide,transparent:true,depthWrite:false,blending:T.AdditiveBlending,toneMapped:false});
 const geom=new T.BufferGeometry(),attr=new T.BufferAttribute(new Float32Array(41*6),3),indices=[];
 for(let i=0;i<80;i+=2)indices.push(i,i+1,i+2,i+1,i+3,i+2);
 geom.setIndex(indices);geom.setAttribute('position',attr);
 const slice=new T.Mesh(geom,light);slice.frustumCulled=false;group.add(slice);
 const dust=new T.InstancedMesh(new T.OctahedronGeometry(1),new T.MeshBasicMaterial({color:0xffd976,toneMapped:false}),24);
 dust.frustumCulled=false;dust.visible=false;scene.add(dust);
 const q=new T.Object3D();let age=1;
 function burst(pos,target,echo=false){
  dust.material.color.set(echo?0x71ffef:0xffd976);
  age=0;dust.position.set(target.x,pos.y+1,target.z);
 }
 function draw(dt,hero,p,reduced){
  group.visible=!!p;
  if(p){
   group.position.copy(hero.position);group.rotation.y=hero.rotation.y;
   const {m,u,f}=p,spin=m===3,slam=m===5,side=m===2?-1:1;
   light.color.set(m===2||m===6||slam?0x5bffeb:0xffc245);
   light.opacity=Math.min(1,Math.max(0,(f-.39)*2))*(1-u)*(reduced?.52:1);
   for(let i=0;i<=40;i++){
    const t=i/40,a=side*(spin?u*8-t*4:slam?t*6.283:Math.min(2,f)*1.72-1.05-t*1.6);
    const radius=slam?.66+u*4.2:spin?1.78:m===4?2.25:1.45;
    for(let j=0;j<2;j++){
     const r=radius-j*(slam?.19:.32)*Math.sin(t*Math.PI);
     if(m===6){
      const phase=t*9+u*6,rr=(.53+.58*t)*(1-.27*j);
      attr.setXYZ(i*2+j,rr*Math.cos(phase),1+rr*Math.sin(phase),t*3.5-1.7);
      continue
     }
     attr.setXYZ(i*2+j,r*Math.sin(a),slam?.14:spin?1.26+.17*Math.sin(a):.9+side*(t-.5)*.89,-r*Math.cos(a))
    }
   }
   attr.needsUpdate=true
  }
  age+=dt;dust.visible=age<.35&&!reduced;
  if(dust.visible){
   const k=age/.35;
   for(let i=0;i<24;i++){
    const a=i*2.4,r=(.18+1.8*k)*(.55+i%5*.14);
    q.position.set(Math.cos(a)*r,k*(1+i%7*.35)-2*k*k,r*Math.sin(a));
    q.scale.set(.042,.18,.042).multiplyScalar(1-k);q.rotation.set(a,k,a+k*2);
    q.updateMatrix();dust.setMatrixAt(i,q.matrix)
   }
   dust.instanceMatrix.needsUpdate=true
  }
 }
 return {draw,burst}
}
export function strikeSound(aud,m,hit){
 if(!aud||aud.state!=='running')return;
 const t=aud.currentTime,heavy=m>2,d=hit?(heavy?.26:.15):.115;
 const g=aud.createGain(),o=aud.createOscillator();
 o.type=hit?'triangle':'sine';o.frequency.setValueAtTime(hit?heavy?180:270:530-m*40,t);
 o.frequency.exponentialRampToValueAtTime(hit?44:107,t+d);
 g.gain.setValueAtTime(.001,t);g.gain.exponentialRampToValueAtTime(hit?.47:.09,t+.008);g.gain.exponentialRampToValueAtTime(.001,t+d);
 o.connect(g).connect(aud.destination);o.start(t);o.stop(t+d);
 const b=aud.createBuffer(1,Math.floor(aud.sampleRate*d),aud.sampleRate),data=b.getChannelData(0);
 for(let i=0;i<data.length;i++)data[i]=(Math.random()*2-1)*(hit?.84:.74);
 const noise=aud.createBufferSource(),filter=aud.createBiquadFilter();
 noise.buffer=b;filter.type='bandpass';filter.frequency.setValueAtTime(hit?3400:800,t);filter.frequency.exponentialRampToValueAtTime(hit?210:2900,t+d*.6);
 noise.connect(filter).connect(g);noise.start(t)
}
