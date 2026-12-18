import fs from 'node:fs'
import assert from 'node:assert/strict'
import {execFileSync} from 'node:child_process'
import { fileURLToPath } from 'node:url'
process.chdir(fileURLToPath(new URL('..',import.meta.url)))
const digits=JSON.parse(fs.readFileSync('tests/font-digits.json'))
const output='build/frames'
fs.mkdirSync(output,{recursive:true})
const wasm=new WebAssembly.Module(execFileSync('unzip',['-p',process.argv[2] || 'build/Dotmos.hachiapp','runtime/app.wasm']))
const data=['current','hours','air'].map(n=>fs.readFileSync('tests/fixtures/'+n+'.json'))
const manual={0:'郑州市中原区',5:'34.8000',6:'113.6700'}
const vault=[Buffer.from('郑州 / 金水区,34.8000,113.6700')], state={}
let app,mem,rows,calls,req=0,pending=0,payload,lines,peak=0,fail=false,textLog=[]
const read=(p,n)=>mem.toString('utf8',p,p+n)
let strict=true,lastPath='',requests=[]
function init(module=wasm){
 app=new WebAssembly.Instance(module,{hachi:{
 canvas640(){},load:(k,d)=>state[k]??d,save:(k,v)=>state[k]=v,
 credential_read(k,p,n){if(vault[k]?.length>n)return -2;return vault[k]?.copy(mem,p,0,n)??-1},
 credential_erase(k){delete vault[k];return 0},
 credential_write(k,p,n){vault[k]=Buffer.from(mem.subarray(p,p+n));return 0},
 clock_read(k,p){mem.writeBigInt64LE(BigInt(JSON.parse(data[0]).current.time)*1000n,p);mem.writeInt32LE(480,p+8);return 1},
 service_submit(p,n){let j=JSON.parse(read(p,n));
  assert.ok(j.origin==='https://api.open-meteo.com'||j.origin==='https://air-quality-api.open-meteo.com','only Open-Meteo origins');
  assert.equal(j.method,'GET');lastPath=j.path;requests.push(j.path);
  assert.match(j.path,/latitude=[0-9.]+&longitude=[0-9.]+/,'request carries manual coordinates');
  assert.doesNotMatch(j.path,/ipwho/);
  if(strict)assert.match(j.path,/latitude=34\.8000&longitude=113\.6700/);
  payload=data[j.origin.includes('air-quality')||j.path.startsWith('/v1/air-quality')?2:j.path.includes('hourly')?1:0];
  if(fail)return -3;return pending=++req},
 service_poll(p,n){if(!pending)return 0;let r=mem.write(JSON.stringify({request:pending,status:200,handle:4,bytes:payload.length}),p);pending=0;return r},
 service_read(h,o,p,n){return payload.copy(mem,p,o,o+n)},service_release(){return 0},
 rect(x,y,w,h,c){calls++;rows.push([x,y,w,h,c])},
 text(x,y,s,c,p,n){assert.doesNotMatch(read(p,n),/[°μ³›–]/);lines++;let str=read(p,n);rows.push([x,y,s,c,str]);textLog.push(str)},
 sprite(x,y,w,h,p,n){
  calls++;let a=p+1,colors=[0,0];for(let i=0;i<mem[p];i++,a+=2){let v=mem.readUInt16LE(a);colors.push((v>>11)*524288+((v>>5)&63)*1024+(v&31)*8)}
  let z=0;while(a<p+n){let v=mem[a++],r=(v&127)+1;assert(z%w+r<=w,"run crosses row");for(let i=0;i<r;i++,z++){let b=mem[a];assert(b>=2&&b<colors.length,"transparent or invalid index");if(b>1)rows.push([x+z%w,y+Math.floor(z/w),1,1,colors[b]]);if(v<128)a++}if(v>=128)a++}assert.equal(z,w*h)
  let dh=2166136261;for(let i=p+5;i<p+n;i++)dh=Math.imul(dh^mem[i],16777619)>>>0;let ch=digits[w+':'+h+':'+dh];if(ch)textLog.push([ch,Math.round(y+h/2),x,x+w])
 }}}).exports
 mem=Buffer.from(app.memory.buffer);app.hachi_init()
}
function fresh(fields={}){
 vault.length=0;pending=0;lastPath='';requests=[]
 for(let [k,v] of Object.entries(fields))vault[k]=Buffer.from(v)
 init()
}
function frame(name,ms=300){rows=[];calls=lines=0;textLog=[];app.hachi_frame(ms);peak=Math.max(peak,calls);assert(calls<=128&&lines<=40,name+' '+calls+' '+lines)
 if(name)console.log(name,calls);if(name)fs.writeFileSync(output+'/'+name+'.json',JSON.stringify(rows));let out=[],num='',line=null,end=0;for(const t of textLog){if(Array.isArray(t)){const [ch,cy,gx,gx2]=t;if(num&&(cy!==line||gx!==end)){out.push(num);num=''}num+=ch;line=cy;end=gx2}else{if(num){out.push(num);num=''}out.push(t)}}if(num)out.push(num);return out.join('|')}
function key(k){app.hachi_event(4,k,0)}
init();for(let j=0;j<8;j++)frame()
assert.equal(requests.length,3)
assert.equal(vault[4].toString(),'coords');assert.equal(vault[0].toString(),'郑州 / 金水区')
assert.equal(vault[5].toString(),'34.8000');assert.equal(vault[6].toString(),'113.6700')
console.log(frame('home'));assert.match(rows.map(a=>a[4]).filter(x=>typeof x==='string').join('|'),/空气质量/)
key(2);console.log(frame('week'));key(4);key(2);console.log(frame('hour'))
key(5);key(1);console.log(frame('astro'));key(5);key(4);console.log(frame('detail'))
key(6);assert.match(frame('settings'),/外观模式/);assert.match(frame(),/场景微动/);assert.match(frame(),/数据状态/)
for(let j=0;j<4;j++)key(4);key(5);assert.match(frame(),/Open-Meteo  \/  CAMS/);assert.match(frame(),/电脑端组件详情填写地区与经纬度。/)
key(6);frame();key(6);frame();key(2);assert.match(frame(null,60001),/金水区/)
fail=true;init();assert.match(frame('offline'),/离线/);assert.match(frame(),/空气质量\|178\|中度/);key(2);assert.match(frame(),/今天/);key(4);assert.match(frame(),/降水概率/)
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
 fresh(manual);for(let j=0;j<8;j++)frame();frame(name)
 key(2);frame();key(4);for(let j=0;j<24;j++){frame();key(2)}key(5);frame()
}
console.log('weather peak',peak)
// Manual-only location flow: no IP lookup, no offline district database.
strict=true
fresh()
let t=frame('unset');assert.match(t,/请到电脑端设置所在地/);assert.match(t,/组件详情填写地区名称和经纬度/);assert.match(t,/等待电脑端配置/)
assert.equal(requests.length,0);key(5);assert.match(frame(),/请到电脑端设置所在地/);assert.equal(requests.length,0)
key(1);assert.match(frame(),/请到电脑端设置所在地/);key(4);assert.match(frame(),/请到电脑端设置所在地/)
key(6);const settingsText=frame()
for(const label of ['外观模式','场景微动','自动返回','立即刷新','数据状态'])assert.ok(settingsText.includes(label))
assert.match(settingsText,/未设置/);assert.match(settingsText,/未设置所在地/);assert.equal(requests.length,0)
for(let j=0;j<4;j++)key(4);key(5);assert.match(frame(),/未设置所在地/);assert.match(frame(),/电脑端组件详情填写地区与经纬度。/)
key(6);frame();key(6);frame();assert.match(frame(),/请到电脑端设置所在地/)
console.log('manual-only empty state OK')
// Incomplete manual values and old name-only records require coordinates.
fresh({0:'郑州市中原区',5:'34.8000'})
t=frame('invalid');assert.match(t,/所在地配置无效/);assert.match(t,/请检查地区名称和经纬度/);assert.match(t,/电脑端配置有误/);assert.equal(requests.length,0)
key(6);assert.match(frame(),/所在地配置无效/);key(6);frame()
fresh({0:'郑州',4:'name'})
assert.match(frame(),/所在地配置无效/);assert.equal(requests.length,0)
fresh({0:'手动区域',5:'-10',6:'10'});assert.match(frame(),/所在地配置无效/);assert.equal(requests.length,0)
fresh({0:'手动区域',6:'113.6700'});assert.match(frame(),/所在地配置无效/);assert.equal(requests.length,0)
fresh({0:'x'.repeat(61),5:'34.8000',6:'113.6700'});assert.match(frame(),/所在地配置无效/);assert.equal(requests.length,0)
console.log('incomplete and invalid coordinates reject OK')
// Explicit coordinates still work when an old method value remains in slot 4.
strict=false
fresh({0:'南京',4:'name',5:'32.0617',6:'118.7778'});frame()
assert.match(lastPath,/latitude=32\.0617&longitude=118\.7778/);assert.match(frame(),/南京/)
fresh({0:'自定城市',4:'coords',5:'32.0617',6:'118.7778'});frame()
assert.match(lastPath,/latitude=32\.0617&longitude=118\.7778/);assert.match(frame(),/自定城市/)
fresh({5:'34.8123',6:'113.6800'});frame()
assert.match(lastPath,/latitude=34\.8123&longitude=113.6800/);assert.match(frame('manual'),/自定坐标/)
console.log('manual label, coordinates and stale method slot OK')
// Clearing the computer fields removes the location instead of keeping old data.
key(2);assert.match(frame(),/七日预报/)
delete vault[0];delete vault[5];delete vault[6]
assert.match(frame(null,5500),/请到电脑端设置所在地/);assert.match(frame(),/等待电脑端配置/)
console.log('clearing manual location OK')
// Appearance and display preferences still come from the computer form.
fresh({...manual,2:'light',3:'30',7:'still,fahrenheit'})
frame();assert.match(lastPath,/latitude=34\.8000&longitude=113\.6700/)
assert.match(frame('named'),/郑州市中原区.*F/)
key(2);frame();assert.match(frame(null,30001),/空气质量/)
console.log('manual location with light theme, Fahrenheit and 30s auto-return OK')
// AQI: HJ 633-2026 real-time report, six 1-hour averages, IAQI rounded up.
const air0=data[2]
const zero={pm2_5:0,pm10:0,ozone:0,nitrogen_dioxide:0,sulphur_dioxide:0,carbon_monoxide:0}
function airWith(vals){const d=JSON.parse(air0);for(const [k,v] of Object.entries(vals))d.current[k]=v;return Buffer.from(JSON.stringify(d))}
data[2]=air0;fresh(manual);for(let j=0;j<8;j++)frame()
assert.match(frame('aqi'),/空气质量\|178\|中度/);key(2);frame();key(4);frame()
console.log('AQI fixture 178 中度 OK')
data[2]=airWith({...zero,pm2_5:35.1});fresh(manual);for(let j=0;j<8;j++)frame()
assert.match(frame(),/空气质量\|51\|良/);console.log('AQI ceil 51 良 OK')
data[2]=airWith({...zero,sulphur_dioxide:900});fresh(manual);for(let j=0;j<8;j++)frame()
assert.match(frame(),/空气质量\|200\|中度/);console.log('AQI SO2 cap 200 OK')
data[2]=airWith({pm2_5:null,pm10:null,ozone:null,nitrogen_dioxide:100,sulphur_dioxide:null,carbon_monoxide:null});fresh(manual);for(let j=0;j<8;j++)frame()
assert.match(frame(),/空气质量\|50\|优/);key(6);frame();for(let j=0;j<4;j++)key(4);key(5);assert.match(frame(),/部分空气污染物缺测/)
console.log('AQI partial 50 OK')
data[2]=airWith({pm2_5:null,pm10:null,ozone:null,nitrogen_dioxide:null,sulphur_dioxide:null,carbon_monoxide:null})
fresh(manual);for(let j=0;j<8;j++)frame();assert.match(frame(),/空气质量\|--/);console.log('AQI missing OK')
data[2]=air0
if(process.env.LEGACY){
 fail=false
 const previous=new WebAssembly.Module(execFileSync('unzip',['-p',process.env.LEGACY,'runtime/app.wasm']))
 vault.length=0;pending=0;requests=[];vault[0]=Buffer.from('郑州金水区,34.8000,113.6700')
 init(previous)
 for(let j=0;j<8;j++)frame()
 assert.equal(vault[2].length,396)
 fail=true;init();frame();frame();frame()
 assert.equal(vault[0].toString(),'郑州金水区')
 assert.equal(vault[4].toString(),'coords')
 assert.equal(vault[5].toString(),'34.8000')
 assert.equal(vault[6].toString(),'113.6700')
 assert.equal(vault[1].length<=512,true)
 key(2);assert.match(frame(),/今天/);key(4);assert.match(frame(),/降水概率/)
 console.log('1.0.2 offline vault migration OK')
}
