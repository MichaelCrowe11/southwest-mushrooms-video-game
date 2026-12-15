// Simulate runs at several update rates with movement and collision logic from the shipped game.
const vm=require('node:vm'), fs=require('node:fs'), assert=require('node:assert/strict');
const view={style:{},hidden:true,addEventListener(){},setAttribute(){},contains(){return true},setPointerCapture(){},getContext(){return{}},append(){},querySelector(){return null}};
const elements={};
const sandbox={cancelAnimationFrame(){},clearTimeout(){},setTimeout(){},console,assert,performance,matchMedia(){return {matches:false}},innerWidth:390,Image:class{set src(val){if(fs.existsSync("dist/"+val))this.onload();else this.onerror()}},requestAnimationFrame(){},document:{...view,getElementById(id){return elements[id]??=({...view,style:{}})},createElement(){return view}},window:view};
const src=fs.readFileSync('dist/game.js','utf8');
const test=`
resize=()=>{};
async function test(){
 for(let rate of [16,30,60,120]){
  let total=0;
  for(let i=0;i<5;i++){
   await start(i,total);
   assert.equal(state,'start');assert.ok(imgs[skies[i]]);assert.ok(imgs[skins[memory.skin]]);assert.equal(!!imgs.boss,i===4);assert.equal(skins.filter(k=>imgs[k]).length,1);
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
 campaignActive=true;memory.campaign={chapter:0,total:0};
 assert.equal(storyCheckpoint({i:1,base:0,score:500},true),false);
 assert.equal(storyCheckpoint({i:0,base:0,score:500},false),false);
 assert.equal(storyCheckpoint({i:0,base:0,score:500},true),true);
 assert.equal(memory.campaign.chapter,1);assert.equal(memory.campaign.total,500);
 assert.equal(storyCheckpoint({i:0,base:0,score:500},true),false);
 campaignActive=false;
 console.log('Story checkpoint and duplicate protection OK');
 G.age=2;steer(0);update(.17);assert.ok(G.jump>0);G.jump=0;syncTouch();assert.equal(touchControls.hidden,false);
 const move=(d,type='pointerdown',detail=0)=>{
  controlMove({type,detail,button:0,preventDefault(){},target:{closest(){return {dataset:{move:d}}}}});
 };
 move(1);assert.equal(G.lane,1);
 move(-1);assert.equal(G.lane,0);
 move(-1,'click',1);assert.equal(G.lane,0);
 move(-1,'click');assert.equal(G.lane,-1);
 move(0);assert.ok(G.jump>0);
 const input=(id,x,y)=>({button:0,pointerId:id,clientX:x,clientY:y});
 canvas.onpointerdown(input(1,60,80));canvas.onpointerdown(input(2,0,0));
 canvas.onpointerup(input(2,0,0));canvas.onpointermove(input(1,100,80));
 assert.equal(G.lane,0);
 pause();assert.equal(touchControls.hidden,true);move(1);assert.equal(G.lane,0);
 action('resume');assert.equal(touchControls.hidden,false);
 innerWidth=1024;syncTouch();assert.equal(touchControls.hidden,true);
 console.log('Tap, swipe, keyboard activation, pause and desktop visibility OK');
}
test()`;
vm.runInNewContext(src+'\n'+test,sandbox).catch(e=>{console.error(e);process.exitCode=1});
