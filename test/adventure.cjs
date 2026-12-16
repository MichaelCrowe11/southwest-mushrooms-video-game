const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const A=vm.runInNewContext(fs.readFileSync('dist/adventure.js','utf8')+'\nSporeAdventure',{});
const at=(s,p)=>{s.x=p.x;s.y=p.y;s.cool=0;s.attack=0},exit={x:.5,y:.15};
const s=A.create(0);const before=s.y;A.update(s,.05);assert.equal(s.y,before);A.update(s,.05,{x:.5,y:0});assert.ok(s.x>.5);assert.ok(A.evade(s));assert.equal(A.evade(s),false);
for(const n of s.nodes){at(s,n);assert.equal(A.act(s),false);for(let k=0;k<2;k++){at(s,s.enemies[n.n]);assert.ok(A.strike(s))}at(s,n);assert.ok(A.act(s))}
assert.ok(A.ready(s));at(s,exit);A.update(s,.01);assert.ok(s.won);
const w=A.create(1);for(let wave=1;wave<=3;wave++){for(let n=0;n<50&&w.wave<wave;n++)A.update(w,.05);assert.equal(w.wave,wave);for(const enemy of w.enemies){for(let n=0;n<2;n++){at(w,enemy);A.strike(w)}assert.equal(enemy.hp,0)}}assert.ok(A.ready(w));at(w,exit);A.update(w,.01);assert.ok(w.won);
const e=A.create(2);at(e,e.companion);assert.ok(A.act(e));e.enemies=[];e.target=exit;for(let i=0;i<500&&!e.won;i++)A.update(e,.05);assert.ok(e.won);
const h=A.create(3);for(const enemy of h.enemies){at(h,enemy);assert.ok(A.strike(h));at(h,enemy);assert.ok(A.strike(h));assert.equal(enemy.hp,0)}assert.ok(A.ready(h));at(h,exit);A.update(h,.01);assert.ok(h.won);
const b=A.create(4);at(b,b.boss);assert.equal(A.strike(b),false);
for(let i=0;i<6;i++){at(b,b.boss);b.boss.cycle=b.boss.hp>3?2.4:1.8;b.boss.hit=false;assert.ok(A.strike(b));b.attack=0;assert.equal(A.strike(b),false)}assert.equal(b.boss.hp,0);at(b,exit);A.update(b,.01);assert.ok(b.won);
const d=A.create(4);d.boss.mark={x:d.x,y:d.y};d.boss.cycle=1.54;A.update(d,.05);assert.equal(d.hp,4);const v=A.create(4);v.boss.mark={x:v.x,y:v.y};v.boss.cycle=1.54;A.evade(v);A.update(v,.05);assert.equal(v.hp,5);
console.log('All five combat missions, guard gating, three defense waves, escort, heavy attack, boss phases and dodge immunity passed');