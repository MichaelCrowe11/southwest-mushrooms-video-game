import assert from 'node:assert/strict';
import {Hunt,sites} from '../dist/wild-rules.js';
import {Strike,power,reach} from '../dist/strike.js';
import {moves,poseOf} from '../dist/impact.js';
const combo=new Strike(),hits=[];
for(let i=0;i<120;++i){
 if(combo.tick(i===0||i===3||i===6,false,false)){hits.push(combo.move);combo.impact()}
}
assert.deepEqual(hits,[1,2,3]);
for(const hz of [15,30,60,90,120]){
 for(const timing of [.37,.20,.08]){
  const p={x:sites[0].x+2.8,z:sites[0].z};
  const h=new Hunt();h.opener=true;
  assert.equal(h.tick(.01,p,0),'aggro');
  const f=h.foe;
  for(let i=0;i<hz*4;i++){
   h.tick(1/hz,p,0);
   if(f.phase==='windup'&&f.left<=timing)break;
  }
  assert.equal(f.phase,'windup');
  h.dodge(p);p.z-=2.8;
  let event;
  for(let i=0;i<hz&&!event;i++)event=h.tick(1/hz,p,0);
  assert.equal(h.hp,3);
  if(timing>.25){assert.equal(event,'avoid');continue}
  assert.equal(event,'perfect');
  const c=new Strike();
  c.tick(true,false,false);c.tick(true,false,false);c.prime();
  assert.equal(c.queued,0);
  for(let i=0;i<45;i++)assert(!c.tick(false,false,false));
  for(let i=0;i<42;i++){
   if(!c.tick(i===0,false,false))continue;
   assert.equal(moves[c.move],'Echo Break');
   assert.equal(poseOf(c).drive,1);
   h.act(p,{power:power[c.move],range:reach[c.move]/100,echo:true})
  }
  assert.equal(f.hp,6);assert(!c.echo);
  c.prime();for(let i=0;i<60;i++)c.tick(false,false,false);
  c.tick(true,false,false);assert.equal(c.move,1);
 }
}
console.log('Rapid taps, five frame rates, early dodges, Echo Break and expiry passed');
