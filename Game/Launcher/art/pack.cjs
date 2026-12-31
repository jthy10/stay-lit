// node pack.cjs  after render.cjs icon.html and render.cjs splash.html: packs Intermediate/Launcher/art/icon-*.png into Game/Build/Windows/Application.ico (which the game's own exe takes on its next full build),
// and the splash into Content/Splash/Splash.bmp, for the game's exe started without the launcher
const fs=require('fs'),path=require('path'),zlib=require('zlib'),o=path.join(__dirname,'../../Intermediate/Launcher/art'),sizes=[16,20,24,32,40,48,64,128,256];
function pixels(b){let i=8,z=[],w,h,t;while(i<b.length){const n=b.readUInt32BE(i),k=b.toString('latin1',i+4,i+8),d=b.subarray(i+8,i+8+n);if(k==='IHDR'){w=d.readUInt32BE(0);h=d.readUInt32BE(4);t=d[9];}if(k==='IDAT')z.push(d);i+=12+n;}
 if(t!==6)throw Error('RGBA wanted');const r=zlib.inflateSync(Buffer.concat(z)),p=Buffer.alloc(w*h*4),s=w*4;
 for(let y=0;y<h;y++){const f=r[y*(s+1)];for(let x=0;x<s;x++){const a=x>3?p[y*s+x-4]:0,u=y?p[(y-1)*s+x]:0,c=x>3&&y?p[(y-1)*s+x-4]:0,q=a+u-c,A=Math.abs(q-a),U=Math.abs(q-u),C=Math.abs(q-c);
  p[y*s+x]=r[y*(s+1)+1+x]+[0,a,u,(a+u)>>1,A<=U&&A<=C?a:U<=C?u:c][f];}}return {w,h,p};}
// Below 256 plain bitmaps: every old corner of Windows reads those.
function dib(b){const {w,h,p}=pixels(b),m=Math.ceil(w/32)*4,H=Buffer.alloc(40),x=Buffer.alloc(w*h*4),a=Buffer.alloc(m*h);H.writeUInt32LE(40,0);H.writeInt32LE(w,4);H.writeInt32LE(h*2,8);H.writeUInt16LE(1,12);H.writeUInt16LE(32,14);H.writeUInt32LE(x.length+a.length,20);
 for(let y=0;y<h;y++)for(let i=0;i<w;i++){const s=((h-1-y)*w+i)*4,d=(y*w+i)*4;x[d]=p[s+2];x[d+1]=p[s+1];x[d+2]=p[s];x[d+3]=p[s+3];if(p[s+3]<128)a[y*m+(i>>3)]|=128>>(i&7);}return Buffer.concat([H,x,a]);}
const im=sizes.map(s=>{const b=fs.readFileSync(path.join(o,`icon-${s}.png`));return s===256?b:dib(b);}),head=Buffer.alloc(6+16*sizes.length);head.writeUInt16LE(1,2);head.writeUInt16LE(sizes.length,4);let at=head.length;
sizes.forEach((s,i)=>{const e=6+16*i;head[e]=head[e+1]=s&255;head.writeUInt16LE(1,e+4);head.writeUInt16LE(32,e+6);head.writeUInt32LE(im[i].length,e+8);head.writeUInt32LE(at,e+12);at+=im[i].length;});
const f=path.join(__dirname,'../../Build/Windows/Application.ico');fs.writeFileSync(f,Buffer.concat([head,...im]));for(const s of [256,512])fs.copyFileSync(path.join(o,`icon-${s}.png`),path.join(__dirname,`icon-${s}.png`));console.log(f,at,'bytes');
{const {w,h,p}=pixels(fs.readFileSync(path.join(o,'splash-960.png'))),n=(w*3+3)&~3,b=Buffer.alloc(54+n*h);b.write('BM');b.writeUInt32LE(b.length,2);b.writeUInt32LE(54,10);b.writeUInt32LE(40,14);b.writeInt32LE(w,18);b.writeInt32LE(h,22);b.writeUInt16LE(1,26);b.writeUInt16LE(24,28);b.writeUInt32LE(n*h,34);
for(let y=0;y<h;y++)for(let x=0;x<w;x++){const q=(y*w+x)*4,d=54+(h-1-y)*n+x*3;b[d]=p[q+2];b[d+1]=p[q+1];b[d+2]=p[q];}const t=path.join(__dirname,'../../Content/Splash');fs.mkdirSync(t,{recursive:true});fs.writeFileSync(path.join(t,'Splash.bmp'),b);for(const n of ['splash-lit.jpg','splash-low.jpg'])fs.copyFileSync(path.join(o,n),path.join(__dirname,n));}
