import fs from 'node:fs'
import assert from 'node:assert/strict'
import {execFileSync} from 'node:child_process'
import { fileURLToPath } from 'node:url'
process.chdir(fileURLToPath(new URL('..',import.meta.url)))
const output='build/frames'
fs.mkdirSync(output,{recursive:true})
const wasm=new WebAssembly.Module(execFileSync('unzip',['-p',process.argv[2] || 'build/Dotmos.hachiapp','runtime/app.wasm']))
const data=['current','hours','air'].map(n=>fs.readFileSync('tests/fixtures/'+n+'.json'))
const manual={0:'郑州市中原区',5:'34.8000',6:'113.6700'}
const vault=[Buffer.from('郑州 / 金水区,34.8000,113.6700')], state={}
let app,mem,rows,calls,req=0,pending=0,payload,lines,peak=0,fail=false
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
 text(x,y,s,c,p,n){assert.doesNotMatch(read(p,n),/[°μ³›–]/);lines++;rows.push([x,y,s,c,read(p,n)])},
 sprite(x,y,w,h,p,n){
  calls++;let a=p+1,colors=[0,0];for(let i=0;i<mem[p];i++,a+=2){let v=mem.readUInt16LE(a);colors.push((v>>11)*524288+((v>>5)&63)*1024+(v&31)*8)}
  let z=0;while(a<p+n){let v=mem[a++],r=(v&127)+1;assert(z%w+r<=w,"run crosses row");for(let i=0;i<r;i++,z++){let b=mem[a];assert(b>=2&&b<colors.length,"transparent or invalid index");if(b>1)rows.push([x+z%w,y+Math.floor(z/w),1,1,colors[b]]);if(v<128)a++}if(v>=128)a++}assert.equal(z,w*h)}
 }}).exports
 mem=Buffer.from(app.memory.buffer);app.hachi_init()
}
function fresh(fields={}){
 vault.length=0;pending=0;lastPath='';requests=[]
 for(let [k,v] of Object.entries(fields))vault[k]=Buffer.from(v)
 init()
}
function frame(name,ms=300){rows=[];calls=lines=0;app.hachi_frame(ms);peak=Math.max(peak,calls);assert(calls<=128&&lines<=40,name+' '+calls+' '+lines)
 if(name)console.log(name,calls);if(name)fs.writeFileSync(output+'/'+name+'.json',JSON.stringify(rows));return rows.filter(a=>typeof a[4]=='string').map(a=>a[4]).join('|')}
function key(k){app.hachi_event(4,k,0)}
const tdown=(x,y)=>app.hachi_event(1,x,y)
const tmove=(x,y)=>app.hachi_event(2,x,y)
const tup=(x,y)=>app.hachi_event(3,x,y)
function tap(x,y){tdown(x,y);tup(x,y);frame(null,0)}
function swipe(x,y,dx,dy){tdown(x,y);frame(null,20);tmove(Math.round(x+dx/2),Math.round(y+dy/2));frame(null,20);tmove(x+dx,y+dy);frame(null,20);tup(x+dx,y+dy);frame(null,0)}
init();for(let j=0;j<8;j++)frame()
assert.equal(requests.length,3)
assert.equal(vault[4].toString(),'coords');assert.equal(vault[0].toString(),'郑州 / 金水区')
assert.equal(vault[5].toString(),'34.8000');assert.equal(vault[6].toString(),'113.6700')
console.log(frame('home'));assert.match(rows.map(a=>a[4]).filter(x=>typeof x==='string').join('|'),/空气质量/)
key(1);console.log(frame('week'));key(2);frame();key(2);console.log(frame('hour'))
key(5);frame();key(3);console.log(frame('astro'));key(5);frame();key(4);console.log(frame('detail'))
key(6);assert.match(frame('settings'),/外观模式/);assert.match(frame(),/场景微动/);assert.match(frame(),/数据状态/)
for(let j=0;j<4;j++)key(4);key(5);assert.match(frame(),/Open-Meteo  \/  CAMS/);assert.match(frame(),/电脑端组件详情填写地区与经纬度。/)
key(6);frame();key(6);frame();key(2);assert.match(frame(null,60001),/金水区/)
fail=true;init();assert.match(frame('offline'),/离线/);assert.match(frame(),/空气质量\|178\|中度/);key(1);assert.match(frame(),/今天/);key(2);frame();key(2);assert.match(frame(),/降水概率/)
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
 key(2);frame();for(let j=0;j<24;j++){frame();key(2)}key(5);frame()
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
key(1);assert.match(frame(),/七日预报/)
delete vault[0];delete vault[5];delete vault[6]
assert.match(frame(null,5500),/请到电脑端设置所在地/);assert.match(frame(),/等待电脑端配置/)
console.log('clearing manual location OK')
// Appearance and display preferences still come from the computer form.
fresh({...manual,2:'light',3:'30',7:'still,fahrenheit'})
frame();assert.match(lastPath,/latitude=34\.8000&longitude=113\.6700/)
assert.match(frame('named'),/郑州市中原区.*F/)
key(1);frame();assert.match(frame(null,30001),/空气质量/)
console.log('manual location with light theme, Fahrenheit and 30s auto-return OK')
// AQI: HJ 633-2026 real-time report, six 1-hour averages, IAQI rounded up.
const air0=data[2]
const zero={pm2_5:0,pm10:0,ozone:0,nitrogen_dioxide:0,sulphur_dioxide:0,carbon_monoxide:0}
function airWith(vals){const d=JSON.parse(air0);for(const [k,v] of Object.entries(vals))d.current[k]=v;return Buffer.from(JSON.stringify(d))}
data[2]=air0;fresh(manual);for(let j=0;j<8;j++)frame()
assert.match(frame('aqi'),/空气质量\|178\|中度/);key(2);frame()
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
// Touch: home cross map, leaf return direction, bottom bar taps.
fresh(manual);for(let j=0;j<8;j++)frame()
assert.match(frame(null,0),/空气质量\|178\|中度/)
assert.match(frame(null,0),/七日.*日月.*详情.*逐小时/)
tap(80,447);assert.match(frame(null,0),/七日预报/)
swipe(300,250,-150,0);assert.match(frame(null,0),/七日预报/)
swipe(200,250,160,0);assert.match(frame(null,0),/空气质量/)
tap(240,447);assert.match(frame(null,0),/日月时刻/)
swipe(300,250,0,-140);assert.match(frame(null,0),/日月时刻/)
swipe(300,250,0,140);assert.match(frame(null,0),/空气质量/)
tap(400,447);assert.match(frame(null,0),/气象详情/)
swipe(300,250,0,140);assert.match(frame(null,0),/气象详情/)
swipe(300,250,0,-140);assert.match(frame(null,0),/空气质量/)
tap(560,447);assert.match(frame(null,0),/逐小时预报/)
swipe(300,250,140,0);assert.match(frame(null,0),/逐小时预报/)
swipe(300,250,-140,0);assert.match(frame(null,0),/空气质量/)
// Home directional swipes use finger direction = destination.
swipe(400,250,-150,0);assert.match(frame(null,0),/七日预报/)
swipe(200,250,150,0);assert.match(frame(null,0),/空气质量/)
swipe(200,250,150,0);assert.match(frame(null,0),/逐小时预报/)
swipe(400,250,-150,0);assert.match(frame(null,0),/空气质量/)
swipe(300,250,0,-150);assert.match(frame(null,0),/日月时刻/)
swipe(300,250,0,150);assert.match(frame(null,0),/空气质量/)
swipe(300,250,0,150);assert.match(frame(null,0),/气象详情/)
swipe(300,250,0,-150);assert.match(frame(null,0),/空气质量/)
// Slow, short and diagonal drags on home do not change page.
tdown(300,250);frame(null,120);tmove(200,250);frame(null,120);tmove(100,250);frame(null,120);tup(100,250);frame(null,0)
assert.match(frame(null,0),/空气质量/)
tdown(300,250);frame(null,10);tmove(270,250);frame(null,10);tup(270,250);frame(null,0)
assert.match(frame(null,0),/空气质量/)
tdown(300,250);frame(null,10);tmove(380,320);frame(null,10);tup(380,320);frame(null,0)
assert.match(frame(null,0),/空气质量/)
// Pressed bottom item shows the inverted fill until release.
tdown(80,447);frame(null,0);assert.ok(rows.some(r=>r[1]===418&&r[2]===160&&r[3]===62),'pressed nav fill')
tup(80,447);assert.match(frame(null,0),/七日预报/)
swipe(200,250,160,0);assert.match(frame(null,0),/空气质量/)
// Hourly chart: tap a column, slow drag previews and commits, fast flick returns.
swipe(200,250,150,0);assert.match(frame(null,0),/逐小时预报/)
const hhmm=m=>{m=((m%1440)+1440)%1440;return String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0')}
const h0=(Math.floor(Number(JSON.parse(data[1]).hourly.time[0])/60)+480)%1440
assert.match(frame(null,0),new RegExp(hhmm(h0)))
tap(404,300);assert.match(frame(null,0),new RegExp(hhmm(h0+4*60)))
tdown(300,300);frame(null,80);tmove(320,300);frame(null,80);tmove(386,300);frame(null,100)
assert.match(frame(null,0),new RegExp(hhmm(h0+3*60)))
frame(null,60);tup(386,300);assert.match(frame(null,0),new RegExp(hhmm(h0+3*60)))
tap(60,300);assert.match(frame(null,0),new RegExp(hhmm(h0)))
tdown(300,300);frame(null,100);tmove(386,300);frame(null,100);tmove(472,300);frame(null,120)
assert.match(frame(null,0),new RegExp(hhmm(h0+22*60)))
app.hachi_event(6,0,0);assert.match(frame(null,0),new RegExp(hhmm(h0)))
// Slow drag left moves forward in time; content follows the finger.
tdown(300,300);frame(null,100);tmove(214,300);frame(null,100);frame(null,160);tup(214,300)
assert.match(frame(null,0),new RegExp(hhmm(h0+1*60)))
tap(60,300);assert.match(frame(null,0),new RegExp(hhmm(h0)))
// Fast flick right has no page to the right: stay and do not commit the preview.
tdown(300,300);frame(null,10);tmove(386,300);frame(null,10);tup(386,300);frame(null,0)
assert.match(frame(null,0),/逐小时预报/)
assert.match(frame(null,0),new RegExp(hhmm(h0)))
// Fast flick left returns home without committing.
tdown(300,300);frame(null,10);tmove(214,300);frame(null,10);tup(214,300);frame(null,0)
assert.match(frame(null,0),/空气质量/)
swipe(200,250,150,0);assert.match(frame(null,0),/逐小时预报/)
tap(576,300);assert.match(frame(null,0),new RegExp(hhmm(h0+6*60)))
tap(60,300);assert.match(frame(null,0),new RegExp(hhmm(h0+3*60)))
tap(300,102);assert.match(frame(null,0),new RegExp(hhmm(h0+3*60)))
console.log('touch navigation and hourly drag OK')
// Settings: row tap selects and confirms; info page; bottom return; no swipe paging.
fresh(manual);for(let j=0;j<8;j++)frame()
key(6);assert.match(frame(null,0),/外观模式/)
tap(300,112);assert.match(frame(null,0),/浅色/);assert.equal(vault[2].toString(),'light')
tap(300,112);assert.match(frame(null,0),/深色/);assert.equal(vault[2].toString(),'dark')
tap(300,112);assert.match(frame(null,0),/自动/);assert.equal(vault[2].toString(),'auto')
tap(300,230);assert.match(frame(null,0),/3 分钟/);assert.equal(vault[3].toString(),'180')
tap(300,348);assert.match(frame(null,0),/Open-Meteo  \/  CAMS/)
tap(200,200);assert.match(frame(null,0),/外观模式/)
swipe(300,200,-150,0);assert.match(frame(null,0),/外观模式/)
tap(80,447);assert.match(frame(null,0),/Open-Meteo  \/  CAMS/)
tap(120,447);assert.match(frame(null,0),/外观模式/)
tap(560,447);assert.match(frame(null,0),/空气质量/)
// Unset home: no paging swipe; the settings hint is tappable.
fresh();assert.match(frame(null,0),/请到电脑端设置所在地/)
swipe(300,250,-150,0);assert.match(frame(null,0),/请到电脑端设置所在地/)
tap(560,447);assert.match(frame(null,0),/外观模式/)
tap(560,447);assert.match(frame(null,0),/请到电脑端设置所在地/)
console.log('touch settings and unset home OK')
// Holding a finger suppresses auto-return until release; idle resumes after.
fresh({...manual,3:'60'});for(let j=0;j<8;j++)frame()
key(1);assert.match(frame(null,0),/七日预报/)
tdown(300,250);frame(null,65000);assert.match(frame(null,0),/七日预报/)
tup(300,250);frame(null,0);assert.match(frame(null,0),/七日预报/)
frame(null,65000);assert.match(frame(null,0),/空气质量/)
console.log('touch idle auto-return OK')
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
 key(1);assert.match(frame(),/今天/);key(2);frame();key(2);assert.match(frame(),/降水概率/)
 console.log('1.0.2 offline vault migration OK')
}
