// node say.mjs <jobs.json> <outdir>   jobs: [{name,text|ph,voice:{am_x:.6,am_y:.4},speed}]
import {KokoroTTS} from 'kokoro-js';import {env,Tensor} from '@huggingface/transformers';import fs from 'fs';import path from 'path';import {writeWav,resample} from './lib.mjs'
env.localModelPath=path.resolve('../models');env.allowRemoteModels=false;env.allowLocalModels=true
const jobs=JSON.parse(fs.readFileSync(process.argv[2])),out=process.argv[3];fs.mkdirSync(out,{recursive:true})
const tts=await KokoroTTS.from_pretrained('onnx-community/Kokoro-82M-v1.0-ONNX',{dtype:'fp32',device:'cpu'})
const V={},vec=(v,n)=>{const s=new Float32Array(256);let w=0;for(const k in v){V[k]??=new Float32Array(fs.readFileSync('node_modules/kokoro-js/voices/'+k+'.bin').buffer.slice(0));w+=v[k];for(let i=0;i<256;i++)s[i]+=V[k][n*256+i]*v[k]}for(let i=0;i<256;i++)s[i]/=w;return s}
let J;const run=async ids=>{const n=Math.min(Math.max(ids.dims.at(-1)-2,0),509),{waveform:w}=await tts.model({input_ids:ids,style:new Tensor('float32',vec(J.voice,J.len??n),[1,256]),speed:new Tensor('float32',[J.speed??1],[1])});return w.data}
tts.generate_from_ids=run
for(J of jobs){const d=J.ph?await run(tts.tokenizer(J.ph,{truncation:true}).input_ids):await tts.generate(J.text,{voice:'am_onyx'});writeWav(path.join(out,J.name+'.wav'),resample(Float64Array.from(d),24000/48000));}
console.log(jobs.length,'said')
