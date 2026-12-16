const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const A=vm.runInNewContext(fs.readFileSync('dist/adventure.js','utf8')+'\nSporeAdventure',{});
const at=(s,p)=>{s.x=p.x;s.y=p.y;s.cool=0},exit={x:.5,y:.15};
for(const i of [0,1,3]){
 const s=A.create(i),before=s.y;A.update(s,.05);assert.equal(s.y,before);
 A.update(s,.05,{x:1,y:0});assert.ok(s.x>.5);
 if(s.m.order){at(s,s.nodes[s.m.order[1]]);assert.equal(A.act(s),false);assert.equal(s.step,0)}
 for(const n of s.m.order||[0,1,2]){at(s,s.nodes[n]);assert.equal(A.act(s),true)}
 assert.ok(A.ready(s));at(s,exit);A.update(s,.01);assert.ok(s.won);
}
const e=A.create(2);at(e,e.companion);assert.ok(A.act(e));e.enemies=[];e.target=exit;for(let i=0;i<500&&!e.won;i++)A.update(e,.05);assert.ok(e.won);
const b=A.create(4);at(b,b.boss);assert.equal(A.act(b),false);
for(let i=0;i<4;i++){at(b,b.boss);b.boss.cycle=2.5;b.boss.hit=false;assert.ok(A.act(b));b.cool=0;assert.equal(A.act(b),false)}
assert.equal(b.boss.hp,0);at(b,exit);A.update(b,.01);assert.ok(b.won);
const d=A.create(4);d.boss.mark={x:d.x,y:d.y};d.boss.cycle=1.59;A.update(d,.05);assert.equal(d.hp,2);
console.log('All five adventure missions, free movement, relay order, escort, boss windows and damage passed');