// Decide from actual delivered frames and viewport area. No model fingerprinting.
export const presets=['Auto','Detail','Battery'];
export class FrameBudget{
 constructor(mode='Auto'){
  this.mode=presets.includes(mode)?mode:'Auto';
  this.level=this.mode==='Detail'?3:this.mode==='Battery'?0:2;
  this.clear();this.fps=0;this.good=0;this.slow=0
 }
 clear(){this.ms=0;this.frames=0;this.late=0}
 sample(ms){
  if(!(ms>0)){this.clear();return false}
  // A suspended tab resets its frame clock on visibilitychange. Repeated
  // long frames while visible should still back off from full resolution.
  if(ms>1600)ms=1600
  this.frames++;this.ms+=ms;if(ms>26)this.late++;
  if(this.ms<1050)return false;
  const late=this.late/this.frames;
  this.fps=Math.round(1000*this.frames/this.ms);this.clear();
  const old=this.level;
  this.good=(this.fps>=54&&late<.08)?this.good+1:0;
  this.slow=(this.fps<36||late>.42)?this.slow+1:0;
  const ceiling=this.mode==='Battery'?0:3;
  if(this.fps<23||this.slow>=2){
   this.level=Math.max(0,this.level-1);this.slow=this.good=0;
  }else if(this.good>=6){
   this.level=Math.min(ceiling,this.level+1);this.good=0
  }
  return this.level!==old
 }
 ratio(w,h,dpr){
  return Math.min(dpr||1,[1.05,1.45,1.88,2.55][this.level],
   Math.sqrt([520000,970000,1550000,2450000][this.level]/Math.max(1,w*h)))
 }
}
export function display(renderer,sun=null){
 let pref='Auto';try{pref=localStorage.getItem('spore-display')||pref}catch{}
 let budget=new FrameBudget(pref);
 const canvas=renderer.domElement;
 const btn=document.getElementById('graphics');
 function apply(){
  const w=canvas.clientWidth||innerWidth,h=canvas.clientHeight||innerHeight;
  const ratio=budget.ratio(w,h,devicePixelRatio);
  if(Math.abs(renderer.getPixelRatio()-ratio)>.005)renderer.setPixelRatio(ratio);
  if(sun)sun.castShadow=renderer.shadowMap.enabled=budget.level>0;
  if(btn)btn.textContent='Graphics · '+budget.mode;
 }
 if(btn)btn.onclick=()=>{
  budget=new FrameBudget(presets[(presets.indexOf(budget.mode)+1)%presets.length]);
  try{localStorage.setItem('spore-display',budget.mode)}catch{}
  apply();summary()
 };
 addEventListener('resize',apply);apply();
 function summary(){
   const el=document.getElementById('frameInfo');
   if(el)el.textContent='WebGL 2  ·  '+canvas.width+' × '+canvas.height+(budget.fps?'  ·  '+budget.fps+' fps':'')+(sun?.castShadow?'  ·  Shadows on':'')
  }
 return {sample(ms){if(budget.sample(ms))apply()},summary}
}
