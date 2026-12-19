// Ground-plane simulation shared by the Story world and the deterministic tests.
export const sites=[
 {id:0,x:-18,z:7,name:'Copper Wash',beast:'Cinderhorn',hp:3,color:0xd85128,gear:'Fleet boots',perk:'Dash recharges 35% faster in the basin.',note:'Inés · “Pip, when your boots wore through, I cut the leather from my own. Look inside the left heel.”'},
 {id:1,x:17,z:-15,name:'Salt Ridge',beast:'Glasswing',hp:4,color:0x147da7,gear:'Echo lens',perk:'Your pulse reaches two metres farther in the wild.',note:'Pip · “There’s a lens in the heel. Through it, the scratches on every case look like handwriting.”'},
 {id:2,x:-17,z:-22,name:'Starfall',beast:'Dusk crown',hp:5,color:0x9344bf,gear:'Ember',perk:'Ember flies with you and draws in gold rings from farther away.',note:'Inés · “I thought I was leaving you a map. Then it folded its wings around my finger.”'}
];
export const gap=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z);
const state=s=>({site:s,x:s.x,z:s.z+1.8,hp:s.hp,phase:'wander',left:0,turn:0,angle:0});
export class Hunt{
 constructor(save={}){
  this.loot=(Number(save?.loot)||0)&7;
  this.cleared=((Number(save?.cleared)||0)&7)|this.loot;
  this.best=sites.map(s=>Number.isFinite(save?.best?.[s.id])&&save.best[s.id]>0?save.best[s.id]:null);
  this.actors=sites.map(s=>state(s));this.time=0;this.track=-1;this.foe=null;
  this.hp=3;this.ready=0;this.immune=0;this.blink=-5;this.burst=-5;this.openAt=-5;this.opened=-1;
 }
 has(i){return !!(this.loot&(1<<i))}
 get master(){return this.loot===7&&this.track>=0}
 free(i){return !(this.master&&this.track===i)&&!!(this.cleared&(1<<i))}
 get armored(){
  const f=this.foe;
  return !!f&&(f.site.id===2||this.opener&&f.hp<=5)&&f.phase!=='rest'&&!(f.phase==='windup'&&f.left<.51)
 }
 get reach(){return this.has(1)?5.65:3.65}
 get dash(){return this.has(0)?.65:1}
 get magnet(){return this.has(2)?2.35:1.15}
 get remaining(){return sites.find(s=>!this.has(s.id))}
 get goal(){return this.foe||sites[this.track]}
 get data(){return {loot:this.loot,cleared:this.cleared,best:this.best.slice()}}
 chest(p){return sites.find(s=>!this.has(s.id)&&this.free(s.id)&&gap(p,s)<2.75)}
 rest(){
  if(this.foe)Object.assign(this.foe,state(this.foe.site),{enraged:false,kickUntil:0});
  this.foe=null;this.hp=3;this.ready=this.immune=0
 }
 evadeNow(p){
  const f=this.foe;
  return !!(f?.bomb&&f.phase==='windup'&&f.left>0&&f.left<=.25&&gap(p,f.mark)<1.85)
 }
 dodge(p){
  if(!this.foe)return;
  this.foe.timed=!!p&&this.evadeNow(p);
  this.immune=this.time+.41;this.blink=this.time
 }
 act(p,attack=null){
  const f=this.foe,t=this.time;
  if(!f){
   const s=this.chest(p);if(!s)return;
   this.loot|=1<<s.id;this.opened=s.id;this.openAt=t;
   this.track=this.remaining?.id??-1;
   return 'treasure'
  }
  if(!attack&&this.ready>t)return 'charging';
  if(gap(p,f)>(attack?.range??this.reach))return 'far';
  if(this.armored&&!attack?.echo)return 'guard';
  const counter=f.phase==='windup'&&f.left<.51;
  this.burst=t;this.ready=Math.max(this.ready,t+(attack?.32:counter?.48:1.06));
  f.hp=Math.max(0,f.hp-(attack?.power??1)*(counter?2:1));
  f.flash=t+.2;
  if(this.opener&&f.hp<=5&&f.hp>0&&!f.enraged){
   f.enraged=true;f.phase='stalk';f.left=0
  }
  if(!f.hp){
   this.cleared|=1<<f.site.id;this.track=f.site.id;this.foe=null;this.hp=3;
   f.phase='gone';
   if(this.master){
    this.elapsed=t-this.started;this.best[this.track]=Math.min(this.elapsed,this.best[this.track]||Infinity);
    this.last=this.track;this.track=-1;return 'master'
   }
   return 'clear'
  }
  if(counter){f.phase='rest';f.left=1.22;return 'counter'}
  return 'hit'
 }
 tick(dt,p,alt){
  this.time+=dt;const t=this.time;
  for(const a of this.actors){
   const s=a.site;if(this.free(s.id)||a===this.foe)continue;
   const u=t*.73+s.id*2;
   a.x=s.x+2.18*Math.sin(u);a.z=s.z+1.63*Math.cos(u);
   a.angle=Math.atan2(2.18*Math.cos(u),-1.63*Math.sin(u));
   if(!this.foe&&gap(p,s)<6.15){
    if(this.opener){a.x=s.x;a.z=s.z;a.angle=Math.atan2(p.x-a.x,p.z-a.z)}
    this.started=t;a.hp=(this.opener?10:s.hp)+(this.master?2:0);a.max=a.hp;
    this.foe=a;this.track=s.id;a.phase='stalk';a.left=1.32;this.hp=3;this.ready=0;return 'aggro'
   }
  }
  const f=this.foe;if(!f)return;
  if(gap(p,f.site)>9.25){this.rest();return 'leave'}
  f.left-=dt;
  const d=gap(p,f)||.001,ux=(p.x-f.x)/d,uz=(p.z-f.z)/d;
  const hurt=()=>{
   if(t<this.immune||alt>.68)return 'avoid';
   this.immune=t+1.12;
   if(--this.hp>0)return 'hurt';
   this.rest();return 'lost'
  };
  if(f.phase==='stalk'){
   f.angle=Math.atan2(ux,uz);
   const step=Math.min(dt*(f.site.id===2?3.65:2.7),Math.max(0,d-2.45));
   f.x+=ux*step;f.z+=uz*step;
   if(f.left<=0&&d<4.7){
    f.bomb=this.opener||f.site.id===1||(f.site.id===2&&f.turn%2===1);f.turn++;
    f.phase='windup';f.left=f.span=(f.site.id===2?.97:1.26)*(this.master?.78:1);
    f.timed=false;f.mark={x:p.x,z:p.z};f.dx=ux;f.dz=uz;f.run=d+1.05;
    return 'cue'
   }
  }else if(f.phase==='windup'&&f.left<=0){
   if(f.bomb){
    f.phase='rest';f.left=1.28;
    if(f.timed){f.timed=false;return 'perfect'}
    return gap(f.mark,p)<1.85?hurt():'avoid'
   }
   f.phase='rush';f.left=f.run/10;f.contact=false
  }else if(f.phase==='rush'){
   const stride=10*Math.min(dt,Math.max(0,f.left+dt));
   f.x+=f.dx*stride;f.z+=f.dz*stride;
   if(f.left<=0){f.phase='rest';f.left=1.21}
   if(!f.contact&&gap(f,p)<1.12){f.contact=true;return hurt()}
   if(f.left<=0&&!f.contact)return 'avoid'
  }else if(f.phase==='rest'&&f.left<=0){f.phase='stalk';f.left=this.master?.35:.67}
 }
}
