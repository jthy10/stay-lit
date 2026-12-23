/* Prepare licensed recordings for the private project. Keeps stereo ambience,
 * converts point sources to mono, and extracts one-shot attacks/footsteps.
 */
const fs = require('node:fs');
const path = require('node:path');
const source = path.join(__dirname,'Audio');
const dest = path.join(__dirname,'AudioCooked');
fs.mkdirSync(dest,{recursive:true});
for (const name of fs.readdirSync(source).filter(v=>v.endsWith('.wav'))) {
    const input=fs.readFileSync(path.join(source,name));
    let offset=12, format, samples;
    while(offset+8<=input.length){
        const size=input.readUInt32LE(offset+4), type=input.toString('ascii',offset,offset+4);
        if(offset+8+size>input.length)throw Error('Truncated recording '+name);
        if(type==='fmt ')format=input.subarray(offset+8,offset+8+size);
        if(type==='data')samples=input.subarray(offset+8,offset+8+size);
        offset+=8+size+(size%2); if(format&&samples)break;
    }
    if(!format||!samples||format.readUInt16LE(0)!==1)throw Error('Unsupported WAV '+name);
    const channels=format.readUInt16LE(2),rate=format.readUInt32LE(4),bits=format.readUInt16LE(14),bytes=bits/8;
    if(bits!==16&&bits!==24&&bits!==32)throw Error('Unexpected PCM bit depth '+bits);
    const sampleCount=Math.floor(samples.length/(channels*bytes));
    const sample=(frame,c)=>samples.readIntLE((frame*channels+c)*bytes,bytes)/(2**(bits-1));
    const mono=frame=>{let sum=0;for(let c=0;c<channels;c++)sum+=sample(frame,c);return sum/channels;};
    const ambience=/^(Rain|Ambience)/.test(name);
    const shot=/^(Rifle|Pistol|Shotgun)/.test(name);
    const step=name.startsWith('Step');
    let peak=0;
    const limit=Math.min(sampleCount,rate*3);
    if(!ambience)for(let f=0;f<limit;f++)peak=Math.max(peak,Math.abs(mono(f)));
    let start=0;
    if(shot||step||name.startsWith('ZombieAttack')){
        const threshold=Math.max(.004,peak*(shot?.06:.035));
        for(let f=0;f<limit;f++)if(Math.abs(mono(f))>=threshold){start=Math.max(0,f-Math.round(rate*.018));break;}
    }
    const duration=name==='Rifle.wav'?.33:shot?1.5:step?.46:name.startsWith('ZombieAttack')?1.6:name==='Rain.wav'?30:ambience?24:2.5;
    const count=Math.min(sampleCount-start,Math.round(rate*duration));
    const targetRate=48000,targetChannels=ambience?channels:1;
    const frames=Math.floor(count*targetRate/rate),output=Buffer.alloc(44+frames*targetChannels*2);
    output.write('RIFF',0);output.writeUInt32LE(output.length-8,4);output.write('WAVEfmt ',8);output.writeUInt32LE(16,16);
    output.writeUInt16LE(1,20);output.writeUInt16LE(targetChannels,22);output.writeUInt32LE(targetRate,24);
    output.writeUInt32LE(targetRate*targetChannels*2,28);output.writeUInt16LE(targetChannels*2,32);output.writeUInt16LE(16,34);
    output.write('data',36);output.writeUInt32LE(output.length-44,40);
    const gain=ambience?1:Math.min(4,(shot?.88:step?.65:.74)/Math.max(peak,.025));
    for(let f=0;f<frames;f++){
        const sourceFrame=start+Math.floor(f*rate/targetRate);
        const next=Math.min(sourceFrame+1,sampleCount-1);
        const fade=Math.min(1,(f+1)/(targetRate*(ambience?.16:.004)),(frames-f)/(targetRate*(ambience?.25:shot?.055:.035)));
        for(let c=0;c<targetChannels;c++){
            const a=ambience?sample(sourceFrame,c):mono(sourceFrame);
            const b=ambience?sample(next,c):mono(next);
            const value=(rate>=targetRate*2?(a+b)/2:a)*fade*gain;
            output.writeInt16LE(Math.round(Math.max(-1,Math.min(1,value))*32767),44+(f*targetChannels+c)*2);
        }
    }
    fs.writeFileSync(path.join(dest,name),output);
    console.log(name,(frames/targetRate).toFixed(2)+'s',targetChannels+'ch',output.length+' bytes');
}
