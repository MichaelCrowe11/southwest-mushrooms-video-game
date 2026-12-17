// Run with npm install --no-save --no-package-lock playwright@1.52.0
// and npx playwright install chromium. Local-only preview; no remote account needed.
const {chromium}=require('playwright');
const {createServer}=require('node:http');
const fs=require('node:fs/promises');
const path=require('node:path');
const assert=require('node:assert/strict');
const root=path.resolve('dist');
const output=path.resolve('build/browser');
const mime={'.html':'text/html','.js':'text/javascript','.css':'text/css','.webp':'image/webp','.png':'image/png','.woff2':'font/woff2'};
const server=createServer(async(req,res)=>{
 try{
  const u=new URL(req.url,'http://localhost');
  const file=path.resolve(root,'.'+(u.pathname==='/'?'/index.html':u.pathname));
  if(!file.startsWith(root+path.sep)){res.writeHead(403).end();return}
  const b=await fs.readFile(file);res.writeHead(200,{'Content-Type':mime[path.extname(file)]||'application/octet-stream'}).end(b);
 }catch{res.writeHead(404).end()}
});
(async()=>{
 await fs.mkdir(output,{recursive:true});
 await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
 let browser;
 const results=[];
 try{
  browser=await chromium.launch({args:['--enable-unsafe-swiftshader','--use-angle=swiftshader']});
  for(const [name,w,h] of [['portrait',390,844],['landscape',844,390]]){
   for(const mode of ['auto','canvas']){
    const context=await browser.newContext({viewport:{width:w,height:h},isMobile:true,hasTouch:true,deviceScaleFactor:2});
    const page=await context.newPage(),errors=[];
    page.on('pageerror',e=>{errors.push(e.message);console.error(name,mode,'page error:',e.stack||e.message)});
    page.on('response',r=>{if(r.status()>=400)errors.push(r.status()+' '+r.url())});
    await page.goto('http://127.0.0.1:'+server.address().port+'/?qa=1&renderer='+mode);
    await page.getByRole('button',{name:'STORY MODE'}).click();
    await page.getByRole('button',{name:'Begin story'}).click();
    await page.locator('.chapter-actor').first().waitFor();
    await page.screenshot({path:path.join(output,name+'-'+mode+'-chapter.png')});
    await page.getByRole('button',{name:'Begin chapter'}).click();
    await page.waitForFunction(()=>window.sporeRunQA.snapshot().state==='adventure'&&window.sporeRunQA.snapshot().adventure?.loaded);
    await page.waitForFunction(()=>window.sporeRunQA.snapshot().audioState==='running');
    const still=await page.evaluate(()=>window.sporeRunQA.snapshot().adventure);
    await page.waitForTimeout(350);
    assert.equal((await page.evaluate(()=>window.sporeRunQA.snapshot().adventure)).y,still.y);
    const pad=await page.locator('#adventureJoystick').boundingBox();assert.ok(pad);
    await page.mouse.move(pad.x+pad.width/2,pad.y+pad.height/2);await page.mouse.down();
    await page.mouse.move(pad.x+pad.width/2,pad.y+pad.height*.16);
    try{await page.waitForFunction(y=>window.sporeRunQA.snapshot().adventure.y<y-.02,still.y,{timeout:15000})}finally{await page.mouse.up()}
    await page.getByRole('button',{name:'Attack',exact:true}).click();
    await page.screenshot({path:path.join(output,name+'-'+mode+'-adventure.png')});
    await page.getByRole('button',{name:'Pause',exact:true}).click();
    await page.getByRole('button',{name:'Save & exit'}).click();
    await page.getByRole('button',{name:'Back',exact:true}).click();
    await page.getByRole('button',{name:'ARCADE',exact:true}).click();
    try {
      await page.waitForFunction(()=>window.sporeRunQA.snapshot().state==='run',{},{timeout:60000,polling:250});
    } catch(e) {
      console.error(name,mode,await page.evaluate(()=>({qa:window.sporeRunQA?.snapshot(),overlay:document.getElementById('overlay')?.innerText})),errors);
      await page.screenshot({path:path.join(output,name+'-'+mode+'-failure.png')});
      throw e;
    }
    const first=await page.evaluate(()=>window.sporeRunQA.snapshot());
    await page.waitForFunction(z=>window.sporeRunQA.snapshot().position>z+2,first.position);
    const later=await page.evaluate(()=>window.sporeRunQA.snapshot());
    assert.ok(later.position>first.position);
    if(mode==='canvas')assert.equal(later.backend,'canvas');
    if(mode==='auto')assert.equal(later.backend,'webgl2','GPU backend must initialize in QA Chromium');
    await page.screenshot({path:path.join(output,name+'-'+mode+'-run.png')});
    await page.getByRole('button',{name:'Pause',exact:true}).click();
    await page.getByRole('button',{name:'Resume',exact:true}).click();
    await page.getByRole('button',{name:'Pause',exact:true}).click();
    await page.getByRole('button',{name:'Title screen',exact:true}).click();
    await page.getByRole('button',{name:'World map',exact:true}).click();
    await page.getByRole('button',{name:'Sonoran Sunrise',exact:true}).click();
    await page.getByRole('button',{name:'Start run',exact:true}).waitFor();
    await page.getByRole('button',{name:'Dust Devil Gorge',exact:true}).click();
    await page.getByRole('button',{name:'Face boss',exact:true}).waitFor();
    assert.deepEqual(errors,[]);
    results.push({name,mode,first,later});
    await context.close();
   }
  }
  await fs.writeFile(path.join(output,'results.json'),JSON.stringify(results,null,2));
  console.log('Browser story entry, rendering, movement, screenshots, pause and resume OK');
 }finally{if(browser)await browser.close();server.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
