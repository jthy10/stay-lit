// node render.cjs <page.html> [out folder]  runs a page in headless Chrome or Edge and saves every <a class=out title=name href=data:> it leaves behind
const fs=require('fs'),path=require('path'),os=require('os'),{execFileSync}=require('child_process');
const here=__dirname,page=process.argv[2],out=process.argv[3]||path.join(here,'../../Intermediate/Launcher/art');fs.mkdirSync(out,{recursive:true});
const uri=(f,t)=>`data:${t};base64,`+fs.readFileSync(path.resolve(here,f)).toString('base64');
let h=fs.readFileSync(path.resolve(here,page),'utf8').replace('/*FACE*/',()=>fs.readFileSync(path.join(here,'face.js'),'utf8')).replace(/%%(.+?)\|(.+?)%%/g,(_,f,t)=>uri(f,t));
const tmp=fs.mkdtempSync(path.join(os.tmpdir(),'litart-')),f=path.join(tmp,'p.html');fs.writeFileSync(f,h.replace('<body','<script>onerror=(m,u,l)=>{document.title=m+" @"+l};onunhandledrejection=e=>onerror(e.reason)</script><body'));
const edge=['C:/Program Files/Google/Chrome/Application/chrome.exe','C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'].find(x=>fs.existsSync(x));
const dom=execFileSync(edge,['--headless=new','--disable-gpu','--no-first-run','--user-data-dir='+path.join(tmp,'u'),'--virtual-time-budget=60000','--dump-dom','file:///'+f.replace(/\\/g,'/')],{maxBuffer:1<<29,stdio:['ignore','pipe','ignore']}).toString();
let n=0;for(const m of dom.matchAll(/<a class="out" title="([^"]+)" href="data:[^,]+,([^"]+)"/g)){fs.writeFileSync(path.join(out,m[1]),Buffer.from(m[2],'base64'));n++;}
console.log(n+' files in '+out);if(!n)console.log('error: '+(dom.match(/<title>(.*?)<.title>/)||[])[1]);try{fs.rmSync(tmp,{recursive:true,force:true})}catch{}
