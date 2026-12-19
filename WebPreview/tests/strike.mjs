import {Strike,power,reach} from '../dist/strike.js';
import {Hunt,sites} from '../dist/wild-rules.js';
import {poseOf} from '../dist/impact.js';
import assert from 'node:assert/strict';
const s=new Strike(),sequence=[];
for(let i=0;i<200;i++){
 if(s.tick([0,13,36,94,150].includes(i),i===150,i===94)){
  sequence.push(s.move);assert.equal(poseOf(s).drive,1);s.impact()
 }
}
assert.deepEqual(sequence,[1,2,3,4,5]);
for(const hz of [7,15,30,60,90,120]){
 const h=new Hunt(),p={x:sites[0].x+2.8,z:sites[0].z},c=new Strike();h.opener=true;
 assert.equal(h.tick(.001,p,0),'aggro');assert.equal(h.foe.hp,10);
 let result,clock=0,tap=false;
 for(let f=0;f<12*hz&&h.foe;f++){
  tap||=f%Math.max(1,Math.round(hz*.23))===0;clock+=60/hz;
  while(clock>=1&&h.foe){
   clock--;
   if(!c.stop)h.tick(1/60,p,0);
   const hit=c.tick(tap,false,false);tap=false;if(hit){
    result=h.act(p,{power:power[c.move],range:reach[c.move]/100});
    if(['clear','counter','hit'].includes(result))c.impact()
   }
  }
 }
 assert.equal(result,'clear','opener at '+hz)
}
console.log('Five strikes and six Copper Wash clears passed')
