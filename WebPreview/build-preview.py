import json
from pathlib import Path
base=Path(__file__).resolve().parent/'dist'
files=['phone-gpu.js','playtest.html','phone-preview.html','signal-basin.html','signal.js','signal-world.js','wild-rules.js','wild.js','strike.js','impact.js','courier.js']
resources={'/'+p:(base/p).read_text() for p in files}
allowed=json.loads((base.parent/'shared.json').read_text())
print("const files="+json.dumps(resources,ensure_ascii=False)+";")
print("const shared=new Set("+json.dumps(allowed)+");")
print("""
export default {
 async fetch(request,env){
  const url=new URL(request.url);
  if(!['GET','HEAD'].includes(request.method))return new Response(null,{status:405});
  let path=url.pathname;
  if(path==='/'||path==='/playtest')path='/playtest.html';
  if(path==='/phone-preview')path+='.html';
  if(path==='/signal-basin')path+='.html';
  if(Object.hasOwn(files,path)){
   return new Response(request.method==='HEAD'?null:files[path],{headers:{
    'Content-Type':(path.endsWith('.js')?'application/javascript':'text/html')+'; charset=utf-8',
    'Cache-Control':'no-store','X-Robots-Tag':'noindex'
   }});
  }
  if(!shared.has(path)&&!shared.has(path+'.html'))return new Response('Missing game asset',{status:404});
  const headers=new Headers();
  if(request.headers.has('range'))headers.set('Range',request.headers.get('range'));
  return env.GAME.fetch('https://spore-run.yellow-block-3adc.workers.dev'+path+url.search,{method:request.method,headers});
 }
};
""")
