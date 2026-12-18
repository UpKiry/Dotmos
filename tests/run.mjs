import fs from 'node:fs'
import assert from 'node:assert/strict'
import {execFileSync} from 'node:child_process'
import { fileURLToPath } from 'node:url'
process.chdir(fileURLToPath(new URL('..',import.meta.url)))
const output='build/frames'
fs.mkdirSync(output,{recursive:true})
const wasm=new WebAssembly.Module(execFileSync('unzip',['-p',process.argv[2] || 'build/Dotmos.hachiapp','runtime/app.wasm']))
const data=['current','hours','air'].map(n=>fs.readFileSync('tests/fixtures/'+n+'.json'))
const vault=[Buffer.from('郑州 / 金水区,34.8000,113.6700')], state={}
let app,mem,rows,calls,req=0,pending=0,payload,lines,peak=0,fail=false
const read=(p,n)=>mem.toString('utf8',p,p+n)
let ipResponse=null, ipCount=0, strict=true, lastPath=''
function init(module=wasm){
app=new WebAssembly.Instance(module,{hachi:{
canvas640(){},load:(k,d)=>state[k]??d,save:(k,v)=>state[k]=v,
credential_read(k,p,n){if(vault[k]?.length>n)return -2;return vault[k]?.copy(mem,p,0,n)??-1},
credential_erase(k){delete vault[k];return 0},
credential_write(k,p,n){vault[k]=Buffer.from(mem.subarray(p,p+n));return 0},
clock_read(k,p){mem.writeBigInt64LE(BigInt(JSON.parse(data[0]).current.time)*1000n,p);mem.writeInt32LE(480,p+8);return 1},
service_submit(p,n){let j=JSON.parse(read(p,n));if(j.origin==='https://ipwho.is'){
assert.equal(j.path,'/?lang=zh-CN&fields=success,country_code,city,region,latitude,longitude')
ipCount++;if(!ipResponse)return -3
payload=Buffer.from(JSON.stringify(ipResponse));return pending=++req
}
lastPath=j.path
if(strict)assert.match(j.path,/latitude=34.8000&longitude=113.6700/);payload=data[j.path.includes('air-quality')?2:j.path.includes('hourly')?1:0];if(fail)return -3;return pending=++req},
service_poll(p,n){if(!pending)return 0;let r=mem.write(JSON.stringify({request:pending,status:200,handle:4,bytes:payload.length}),p);pending=0;return r},
service_read(h,o,p,n){return payload.copy(mem,p,o,o+n)},service_release(){return 0},
rect(x,y,w,h,c){calls++;rows.push([x,y,w,h,c])},
text(x,y,s,c,p,n){assert.doesNotMatch(read(p,n),/[°μ³›–]/);lines++;rows.push([x,y,s,c,read(p,n)])},
sprite(x,y,w,h,p,n){
 calls++;let a=p+1,colors=[0,0];for(let i=0;i<mem[p];i++,a+=2){let v=mem.readUInt16LE(a);colors.push((v>>11)*524288+((v>>5)&63)*1024+(v&31)*8)}
 let z=0;while(a<p+n){let v=mem[a++],r=(v&127)+1;assert(z%w+r<=w,"run crosses row");for(let i=0;i<r;i++,z++){let b=mem[a];assert(b>=2&&b<colors.length,"transparent or invalid index");if(b>1)rows.push([x+z%w,y+Math.floor(z/w),1,1,colors[b]]);if(v<128)a++}if(v>=128)a++}assert.equal(z,w*h)}
}}).exports
mem=Buffer.from(app.memory.buffer);app.hachi_init()
}
function frame(name,ms=300){rows=[];calls=lines=0;app.hachi_frame(ms);peak=Math.max(peak,calls);assert(calls<=128&&lines<=40,name+' '+calls+' '+lines)
if(name)console.log(name,calls);if(name)fs.writeFileSync(output+'/'+name+'.json',JSON.stringify(rows));return rows.filter(a=>typeof a[4]=='string').map(a=>a[4]).join('|')}
function key(k){app.hachi_event(4,k,0)}
init();for(let j=0;j<8;j++)frame()
assert.equal(req,3)
console.log(frame('home'));key(2);console.log(frame('week'));key(4);key(2);console.log(frame('hour'));key(4);console.log(frame('rain'))
key(5);key(1);console.log(frame('astro'));key(5);key(4);console.log(frame('detail'));key(6);frame('settings');key(5);frame('location');key(6);key(6);key(2)
assert.match(frame(null,60001),/金水区/)
fail=true;init();assert.match(frame('offline'),/离线/);key(2);assert.match(frame(),/今天/);key(4);assert.match(frame(),/降水概率/)
console.log('peak',peak,'cache',vault.map(v=>v.length))
// Exercise other weather branches using test-only forecasts.
fail=false
let cur=JSON.parse(data[0]),hrs=JSON.parse(data[1])
for(const [name,c,hour] of [['day',0,13],['dusk',0,17],['dawn',0,7],['night',0,22],['storm',95,12],['snow',71,15],['fog',45,13]]){
 cur.current.time=cur.daily.time[0]+hour*3600+1200
 cur.current.temperature_2m=hour===13?24:-12;cur.current.weather_code=c
 cur.daily.temperature_2m_min.fill(hour===13?14:-13);cur.daily.temperature_2m_max.fill(26)
 cur.daily.weather_code.fill(c);cur.current.uv_index=hour===13?6:0;cur.current.relative_humidity_2m=52;cur.daily.precipitation_probability_max.fill(hour===13?10:58)
 hrs.hourly.time[0]=cur.current.time-1200;hrs.hourly.weather_code.fill(c);hrs.hourly.precipitation.fill(4.2)
 data[0]=Buffer.from(JSON.stringify(cur));data[1]=Buffer.from(JSON.stringify(hrs))
 init();for(let j=0;j<8;j++)frame();frame(name)
 key(2);frame();key(4);for(let j=0;j<24;j++){frame();key(2)}key(4);frame()
}
console.log('weather peak',peak)
// Public DNS example response. No test contacts a service.
strict=false
const cn={success:true,country_code:"CN",region:"江苏省",city:"南京",latitude:32.0616657,longitude:118.7777759}
function fresh(fields={}){
 vault.length=0;pending=0;lastPath=''
 for(let [k,v] of Object.entries(fields))vault[k]=Buffer.from(v)
 init()
}
ipResponse=cn
fresh()
assert.match(frame(),/正在通过公网/)
assert.match(frame('ip'),/南京/)
assert.equal(lastPath,'')
key(5);frame()
assert.match(lastPath,/latitude=32.0617&longitude=118.7778/)
assert.equal(vault[0].toString(),'南京')
assert.equal(vault[4].toString(),'coords')
for(let i=0;i<6;i++)frame()
init();assert.match(frame(),/南京/);assert.equal(ipCount,1)
key(6);key(4);key(5);for(let i=0;i<5;i++)frame()
key(4);assert.match(frame('refine'),/江苏.*南京/)
key(6);key(6);assert.match(frame(),/南京/)
ipResponse={...cn,country_code:'US'}
fresh();frame();assert.match(frame('foreign'),/境外/)
key(5);assert.match(frame(),/所在地/)
ipResponse=null;fresh();assert.match(frame('ipfailed'),/暂时无法/)
fresh({0:'郑州市中原区',4:'name',2:'light',7:'still,fahrenheit',3:'30'})
frame();assert.match(lastPath,/latitude=34\./)
assert.match(frame('named'),/郑州市中原区.*F/)
key(2);frame();assert.match(frame(null,30001),/PM2.5/)
fresh({0:'手动区域',4:'coords',5:'34.8123',6:'113.6800'})
frame();assert.match(lastPath,/latitude=34.8123&longitude=113.6800/)
vault[4]=Buffer.from('ip');frame(null,5500);frame()
key(6);assert.match(frame(),/手动区域/)
fresh({0:'未知地名',4:'name'});assert.match(frame(),/请检查地区配置/);assert.equal(lastPath,'')
fresh({0:'手动区域',4:'coords',5:'-10',6:'10'});assert.match(frame(),/请检查地区配置/);assert.equal(lastPath,'')
console.log('IP, correction, cancellation, settings and coordinate validation OK')
if(process.env.LEGACY){
 const previous=new WebAssembly.Module(execFileSync('unzip',['-p',process.env.LEGACY,'runtime/app.wasm']))
 vault.length=0;vault[0]=Buffer.from('郑州金水区,34.8000,113.6700')
 init(previous)
 for(let j=0;j<8;j++)frame()
 assert.equal(vault[2].length,396)
 fail=true;init();frame();frame();frame()
 assert.equal(vault[0].toString(),'郑州金水区')
 assert.equal(vault[4].toString(),'coords')
 assert.equal(vault[5].toString(),'34.8000')
 assert.equal(vault[6].toString(),'113.6700')
 assert(vault[1].length<=512)
 key(2);assert.match(frame(),/今天/);key(4);assert.match(frame(),/降水概率/)
 console.log('1.0.2 offline vault migration OK')
}
