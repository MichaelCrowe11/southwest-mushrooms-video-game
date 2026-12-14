// Simulate runs at several update rates with movement and collision logic from the shipped game.
const vm=require('node:vm'), fs=require('node:fs'), assert=require('node:assert/strict');
const view={style:{},hidden:true,addEventListener(){},setAttribute(){},getContext(){return{}},append(){},querySelector(){return null}};
const sandbox={cancelAnimationFrame(){},clearTimeout(){},setTimeout(){},console,assert,performance,matchMedia(){return {matches:false}},innerWidth:800,Image:class{},requestAnimationFrame(){},document:{...view,getElementById(){return view},createElement(){return view}},window:view};
const src=fs.readFileSync('dist/game.js','utf8');
const test=`
ready=true;resize=()=>{};
async function test(){
 for(let rate of [16,30,60,120]){
  let total=0;
  for(let i=0;i<5;i++){
   await start(i,total);
   let frames=0,boosted=false;
   while(state!=='over'&&frames++<rate*60){
    let next=G.list.find(o=>!o.done&&o.z>G.z&&o.z-G.z<8&&(o.type===i||o.type==='orb'));
    if(next&&next.x!==G.lane)steer(Math.sign(next.x-G.lane));
    if(G.cue==="JUMP!"&&G.cueTime>0&&!G.jump)steer(0);
    update(1/rate);boosted=boosted||G.rush>0;
   }
   assert.equal(state,'over');assert.equal(G.hp,3);assert.ok(G.harvest>=G.goal);assert.equal(G.base,total);assert.ok(boosted);assert.ok(memory.won[i]);
   total+=G.score; console.log(rate+' fps',names[i],G.harvest+'/'+G.goal,G.hp+' hearts',G.score+' pts', 'rush',boosted)
  }
 }
 await start(4); for(let j=0;j<3000&&state!=='over';j++)update(1/60);
 assert.equal(G.hp,0);assert.equal(state,'over');
 await start(0);assert.equal(G.score,0);assert.equal(G.hp,3);
 console.log('Loss and retry OK');
}
test()`;
vm.runInNewContext(src+'\n'+test,sandbox).catch(e=>{console.error(e);process.exitCode=1});
