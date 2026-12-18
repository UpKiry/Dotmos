// Open-Meteo, JSON numeric fields only. Skip units objects by matching exact keys.
static const char *paths[]={
"&current=temperature_2m,apparent_temperature,relative_humidity_2m,weather_code,wind_speed_10m,wind_direction_10m,surface_pressure,visibility,uv_index&daily=temperature_2m_min,temperature_2m_max,precipitation_probability_max,weather_code,sunrise,sunset&forecast_days=7",
"&hourly=temperature_2m,weather_code,precipitation_probability,precipitation&forecast_hours=24",
"&current=pm2_5,pm10"};
static int due[3],req,kind,started,failed[3],pollAt,airStamp;
static char body[4097],evt[513];
static const char *field(const char*s,const char*k){
 while(*s){if(*s++!='"')continue;
 const char*a=k,*b=s;while(*a&&*a==*b){a++;b++;}
 if(!*a&&*b=='"'&&b[1]==':'){b+=2;while(*b==' ')b++;return b;}
 }return "";
}
static int decimal(const char**p,int scale){
 const char*s=*p;int sign=1,n=0;if(*s=='-'){sign=-1;s++;}
 if(*s<'0'||*s>'9'){if(*s=='n'&&s[1]=='u'&&s[2]=='l'&&s[3]=='l')*p=s+4;return NA;}
 while(*s>='0'&&*s<='9'){if(n>210000000)return NA;n=n*10+*s++-'0';}
 if(scale>1&&n>100000)return NA;
 n*=scale;
 if(*s=='.'){s++;int f=scale;while(*s>='0'&&*s<='9'){if(f>1){f/=10;n+=f*(*s-'0');}else if(f){n+=*s>='5';f=0;}s++;}}
 *p=s;return sign*n;
}
static int integer(const char*s,const char*k){const char*p=field(s,k);return decimal(&p,1);}
static int minuteOf(int t){return t>0?t/60+480:0;}
static void series(const char*s,const char*k,Day*d,int n,int offset,int scale){
 const char*a=field(s,k);
 for(int i=0;i<n;i++){
 int q=NA;if(*a=='['||*a==','){a++;q=decimal(&a,scale);}
 if(offset>=6&&q!=NA)q=minuteOf(q)%1440;
 *((int*)((char*)&d[i]+offset*sizeof(int)))=q;
 }}
static void emptyWeather(void){
 for(unsigned i=0;i<sizeof(w)/4;i++)((int*)(void*)&w)[i]=NA;
 w.stamp=w.hour0=w.day0=airStamp=0;
}
static int parseFeed(int index){
 if(index==1){
 const char*h=field(body,"hourly"),*a=field(h,"time");
 if(*a!='[')return 0;
 a++;int t=minuteOf(decimal(&a,1));if(!t)return 0;
 w.hour0=t;
 series(h,"temperature_2m",w.h,24,0,1);series(h,"weather_code",w.h,24,1,1);
 series(h,"precipitation_probability",w.h,24,2,1);series(h,"precipitation",w.h,24,3,10);
 return 1;
 }
 const char*c=field(body,"current");int t=minuteOf(integer(c,"time"));if(!t)return 0;
 if(index==2){w.pm25=integer(c,"pm2_5");w.pm10=integer(c,"pm10");airStamp=t;return 1;}
 const char*d=field(c,"daily"),*a=field(d,"time");
 if(*a!='['||integer(c,"temperature_2m")==NA)return 0;
 a++;int day=minuteOf(decimal(&a,1));if(!day)return 0;
 w.stamp=t;w.day0=day;
 w.temp=integer(c,"temperature_2m");w.code=integer(c,"weather_code");w.feel=integer(c,"apparent_temperature");
 w.hum=integer(c,"relative_humidity_2m");w.wind=integer(c,"wind_speed_10m");w.dir=integer(c,"wind_direction_10m");
 w.pressure=integer(c,"surface_pressure");w.vis=integer(c,"visibility");w.uv=integer(c,"uv_index");
 series(d,"temperature_2m_min",w.d,7,4,1);series(d,"temperature_2m_max",w.d,7,5,1);
 series(d,"weather_code",w.d,7,1,1);series(d,"precipitation_probability_max",w.d,7,2,1);
 series(d,"sunrise",w.d,7,6,1);series(d,"sunset",w.d,7,7,1);
 return 1;
}
static char* add(char*s,const char*t){while(*t)*s++=*t++;*s=0;return s;}
static char* coord(char*s,int n){
 for(int f=1000000;f;f/=10){if(f==1000)*s++='.';if(f<=10000||n>=f)*s++='0'+n/f%10;}*s=0;return s;}
static int submit(int i){
 char msg[700];char*s=add(msg,i==2?"{\"op\":\"http\",\"origin\":\"https://air-quality-api.open-meteo.com\",\"method\":\"GET\",\"path\":\"/v1/air-quality?latitude=":"{\"op\":\"http\",\"origin\":\"https://api.open-meteo.com\",\"method\":\"GET\",\"path\":\"/v1/forecast?latitude=");
 s=coord(s,lat);s=coord(add(s,"&longitude="),lon);
 s=add(s,"&timezone=Asia%2FShanghai&timeformat=unixtime");s=add(add(s,paths[i]),"\"}");
 return hachi_service_submit(msg,s-msg);
}
// Keep one versioned snapshot within a single 512-byte vault record.
typedef struct {
 int magic,x,y,air;
 char label[64];
 int values[sizeof(Weather)/4-31*8];
 short days[7][8];
 short hours[24][4];
} Cache;
_Static_assert(sizeof(Cache)<=512,"cache size");
static Cache cache;
static int validPoint(int y,int x){return y>=30000&&y<=540000&&x>=730000&&x<=1360000;}
static void cacheFeed(int i,int save){
 (void)i;
 if(save){
 cache.magic=0x444d5303;cache.x=lat;cache.y=lon;cache.air=airStamp;
 add(cache.label,place);
 __builtin_memcpy(cache.values,&w,sizeof(cache.values));
 for(int j=0;j<7;j++){
  Day*d=&w.d[j];short*q=cache.days[j];
  q[0]=d->code;q[1]=d->pop;q[2]=d->lo;q[3]=d->hi;q[4]=d->sunrise;q[5]=d->sunset;
 }
 for(int j=0;j<24;j++){
  Day*d=&w.h[j];short*q=cache.hours[j];
  q[0]=d->temp;q[1]=d->code;q[2]=d->pop;q[3]=d->rain;
 }
 hachi_credential_write(1,&cache,sizeof(cache));
 }else if(hachi_credential_read(1,&cache,sizeof(cache))==sizeof(cache)&&cache.magic==0x444d5303&&
           ((!lat&&validPoint(cache.y,cache.x))||(cache.x==lat&&cache.y==lon))){
 if(!lat){lat=cache.y;lon=cache.x;cache.label[63]=0;add(place,cache.label);}
 airStamp=cache.air;__builtin_memcpy(&w,cache.values,sizeof(cache.values));
 for(int j=0;j<7;j++){
  Day*d=&w.d[j];short*q=cache.days[j];
  d->code=q[0];d->pop=q[1];d->lo=q[2];d->hi=q[3];d->sunrise=q[4];d->sunset=q[5];
 }
 for(int j=0;j<24;j++){
  Day*d=&w.h[j];short*q=cache.hours[j];
  d->temp=q[0];d->code=q[1];d->pop=q[2];d->rain=q[3];
 }
 }}
enum {IP_IDLE,IP_PENDING,IP_BUSY,IP_FOUND,IP_FAILED,IP_ABROAD};
static int ipState,ipLat,ipLon;
static char ipCity[64];
static int prefix(const char*s,const char*k){
 int n=0;while(k[n]&&s[n]==k[n])n++;return k[n]?0:n;
}
static int equal(const char*a,const char*b){int n=prefix(a,b);return !b[0]?!a[0]:n&&!a[n];}

static void finishIP(int ok){
 req=0;ipState=IP_FAILED;
 if(!ok||!prefix(field(body,"success"),"true"))return;
 const char*cc=field(body,"country_code");
 if(!prefix(cc,"\"CN\"")&&!prefix(cc,"\"HK\"")&&!prefix(cc,"\"MO\"")&&!prefix(cc,"\"TW\"")){ipState=IP_ABROAD;return;}
 const char*y=field(body,"latitude"),*x=field(body,"longitude");
 ipLat=decimal(&y,10000);ipLon=decimal(&x,10000);
 if(!validPoint(ipLat,ipLon))return;
 const char*c=field(body,"city");if(*c++!='"')return;
 int i=0;while(*c&&*c!='"'&&i<42){
 if(*c==','||*c=='\\'||(unsigned char)*c<32)return;
 ipCity[i++]=*c++;
 }
 if(*c!='"'||!i)return;
 ipCity[i]=0;ipState=IP_FOUND;
}
static void finishFeed(int ok){
 if(kind==3){finishIP(ok);return;}
 if(!kind)offline=!ok;
 if(ok){failed[kind]=0;due[kind]=elapsed+(kind?3600000:900000);if(kind==1&&now>0)due[1]=elapsed+(60-now%60)*60000;cacheFeed(kind,1);}
 else {if(failed[kind]<5)failed[kind]++;due[kind]=elapsed+(15000<<failed[kind]);}
 req=0;
}
static void network(void){
 if((!lat&&ipState!=IP_PENDING&&ipState!=IP_BUSY)||elapsed<pollAt)return;
 pollAt=elapsed+250;
 int n=hachi_service_poll(evt,512);
 if(n>0&&n<=512){
 evt[n]=0;int id=integer(evt,"request"),h=integer(evt,"handle"),size=integer(evt,"bytes");
 int ok=req>0&&id==req&&integer(evt,"status")==200&&size>0&&size<=4096&&hachi_service_read(h,0,body,size)==size;
 if(h>=0)hachi_service_release(h);
 if(req>0&&id==req){if(ok)body[size]=0;finishFeed(ok&&(kind==3||parseFeed(kind)));}return;}
 if(req){if(elapsed-started>45000)finishFeed(0);return;}
 if(ipState==IP_PENDING){
 static const char query[]="{\"op\":\"http\",\"origin\":\"https://ipwho.is\",\"method\":\"GET\",\"path\":\"/?lang=zh-CN&fields=success,country_code,city,region,latitude,longitude\"}";
 kind=3;ipState=IP_BUSY;started=elapsed;req=hachi_service_submit(query,sizeof(query)-1);
 if(req<=0)finishIP(0);
 return;
 }
 if(!lat)return;
 for(int i=0;i<3;i++)if(elapsed>=due[i]){started=elapsed;kind=i;req=submit(i);if(req<=0)finishFeed(0);return;}
}
