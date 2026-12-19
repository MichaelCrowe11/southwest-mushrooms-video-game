import assert from 'node:assert/strict';
import {Hunt,sites,gap} from '../dist/wild-rules.js';
let runs=0;
for(const fps of [7,15,24,30,60,90,120]){
 for(const order of [[0,1,2],[1,0,2],[2,1,0],[1,2,0],[2,0,1],[0,2,1]]){
  let g=new Hunt();
  for(const i of order){
   const p=sites[i],dt=1/fps;
   assert.equal(g.tick(dt,p,0),'aggro');
   const events=[];
   for(let frame=0;frame<fps*30&&g.foe;frame++){
    const a=g.foe;
    if(a.phase==='windup'&&a.left<.44&&gap(a,p)<=g.reach)events.push(g.act(p));
    else events.push(g.tick(dt,p,0))
   }
   assert(events.includes('counter'));assert(!events.includes('hurt'));
   assert.equal(g.free(i),true);assert(!g.has(i));
   g=new Hunt(g.data);assert.equal(g.act(p),'treasure');assert(g.has(i));assert(!g.act(p))
  }
  g=new Hunt(g.data);assert.equal(g.loot,7);assert.equal(g.magnet,2.35);assert.equal(g.reach,5.65);assert.equal(g.dash,.65);runs++
 }
 for(const s of sites){
  const g=new Hunt(),p={...s};g.tick(.01,p,0);
  assert(!g.chest(p));
  let lost=false;
  for(let j=0;j<fps*28;j++){if(g.tick(1/fps,p,0)==='lost'){lost=true;break}}
  assert(lost);assert.equal(g.hp,3);assert.equal(g.loot,0);
  g.tick(.01,p,0);p.z+=10;assert.equal(g.tick(.01,p,0),'leave');
  assert.equal(g.foe,null);p.z-=10;g.tick(.01,p,0);if(s.id===2){assert.equal(g.act(p),'guard');assert.equal(g.foe.hp,5)}
  else {assert.equal(g.act(p),'hit');assert.equal(g.act(p),'charging')}
  let saves=0;
  for(let j=0;j<fps*16;j++){
   const f=g.foe;
   if(f.phase==='windup'&&f.left<.16)g.dodge();
   if(g.tick(1/fps,p,1)==='avoid')saves++
  }
  assert(saves>1);assert.equal(g.hp,3)
 }
}
console.log(runs,'basin clears with saves, losses, dodges and retreats passed')
for(const fps of [7,15,24,30,60,90,120]){
 let g=new Hunt({loot:7});
 for(const s of sites){
  assert(g.free(s.id));g.track=s.id;assert(!g.free(s.id));
  assert.equal(g.tick(1/fps,s,0),'aggro');assert.equal(g.foe.hp,s.hp+2);
  let result;
  for(let f=0;f<fps*30&&g.foe;f++){
   if(g.foe.phase==='windup'&&g.foe.left<.45)result=g.act(s);
   else g.tick(1/fps,s,0)
  }
  assert.equal(result,'master');assert.equal(g.track,-1);assert(g.free(s.id));
  assert(g.best[s.id]>0);const last=g.elapsed;g=new Hunt(g.data);
  assert.equal(g.best[s.id],last);assert.equal(g.loot,7);assert.equal(g.foe,null)
 }
}
console.log('21 timed master rematches passed with persistent gear and best times');
