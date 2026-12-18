// PC fields 0,2..7 and weather snapshot 1 share the eight host slots.
static int migrate;
static int mode,idle,timeout,configAt,refreshAt,configError,info,ipOffered;
static void go(int p){page=p;sel=age=idle=info=0;if(p==LOCATION)locationInit();}
static void resetPlace(void){
 emptyWeather();req=0;offline=0;
 for(int i=0;i<3;i++)due[i]=failed[i]=0;
}
static void openIP(void){
 go(IPLOC);ipOffered=1;ipState=IP_PENDING;pollAt=0;
}
static void cancelIP(void){
 if(kind==3)req=0;
 ipState=IP_IDLE;
}
static int putField(int slot,const char*s){
 return *s?hachi_credential_write(slot,s,len(s)):hachi_credential_erase(slot);
}
static void writeLocation(void){
 char y[16],x[16];coord(y,lat);coord(x,lon);
 int err=putField(0,place);
 err|=putField(5,y);err|=putField(6,x);err|=putField(4,"coords");
 configError=err!=0;ipOffered=0;
}
static void saveLocation(void){
 migrate=0;writeLocation();resetPlace();
}
// Recover the 1.0.x record before reusing its two auxiliary slots as text fields.
// One isolated entry: up to three reads, two small preference writes and
// a snapshot. Split the four location writes into the next entry.
static void upgradeConfig(void){
 if(migrate==2){writeLocation();migrate=0;return;}
 typedef struct {int x,y,stamp,values[96];} Old;
 Old record;
 for(int i=0;i<3;i++){
  int n=hachi_credential_read(i+1,&record,sizeof(record));
  if(n!=sizeof(record))continue;
  if(record.x==lat&&record.y==lon&&record.stamp>0){
   if(!i){__builtin_memcpy(&w,record.values,sizeof(Weather)-sizeof(w.h));w.hour0=0;w.pm25=w.pm10=NA;}
   if(i==1){w.hour0=record.stamp;for(int j=0;j<24;j++)__builtin_memcpy(w.h+j,record.values+4*j,16);}
   if(i==2){airStamp=record.stamp;w.pm25=record.values[0];w.pm10=record.values[1];}
  }
  if(i==1)putField(2,mode==1?"light":mode==2?"dark":"auto");
  if(i==2)putField(3,timeout==60?"60":timeout==30?"30":timeout==180?"180":"0");
 }
 if(!motion)putField(7,fahrenheit?"still,fahrenheit":"still");
 cacheFeed(0,1);migrate=2;
}
static void readField(int slot,char*s,int cap){
 int n=hachi_credential_read(slot,s,cap-1);
 s[n>0?n:0]=0;
}
static int parseCoord(const char*s){
 if(*s<'0'||*s>'9')return NA;
 int n=decimal(&s,10000);return *s?NA:n;
}
static int namedPoint(const char*name,int*y,int*x){
 // Prefix matches must consume the city, then an entire district.
 for(unsigned i=0;i<sizeof(lc)/sizeof(lc[0]);i++){
  int n=prefix(name,lc[i].name);if(!n)continue;
  const char*s=name+n;
  if(prefix(s,"市"))s+=3;
  if(*s=='/')s++;
  const unsigned char*r=ld+lc[i].start;
  for(int j=0;j<lc[i].count;j++){
   const char*a=(const char*)r+4;
   int k=prefix(s,a);const char*b=s+k;
   if(!*s||(k&&(!*b||equal(b,"区")||equal(b,"县")||equal(b,"市")))){
    *y=(r[0]+r[1]*256)*10;*x=730000+(r[2]+r[3]*256)*10;return 1;
   }
   r+=5+len(a);
  }
 }
 return 0;
}
static int hasOption(const char*s,const char*key){
 while(*s){int n=prefix(s,key);if(n&&(!s[n]||s[n]==','))return 1;
 while(*s&&*s!=',')s++;
 if(*s)s++;}
 return 0;
}
static void readConfig(void){
 char label[96],method[18],ys[18],xs[18],look[18],back[18],pref[32];
 readField(0,label,sizeof(label));readField(4,method,sizeof(method));
 readField(5,ys,sizeof(ys));readField(6,xs,sizeof(xs));
 readField(2,look,sizeof(look));readField(3,back,sizeof(back));readField(7,pref,sizeof(pref));
 if(*look)mode=equal(look,"dark")?2:equal(look,"light")?1:0;
 if(*back)timeout=equal(back,"0")?0:equal(back,"30")?30:equal(back,"180")?180:60;
 fahrenheit=hasOption(pref,"fahrenheit");
 if(*pref||*method)motion=!hasOption(pref,"still");
 configError=0;
 int y=0,x=0,j=0;
 while(label[j]&&label[j]!=',')j++;
 if(label[j]&&!*method){
  // Read v1.0.x's single combined field without rewriting the old location.
  label[j]=0;const char*s=label+j+1;
  y=decimal(&s,10000);
  if(*s==','){s++;x=decimal(&s,10000);if(*s)x=0;}
  if(validPoint(y,x)&&*label&&j<=60)migrate=1;
 }else if(equal(method,"ip")||(!*method&&!*label&&!*xs&&!*ys)){
  if(!ipOffered){
   if(!lat)cacheFeed(0,0);
   openIP();
  }
  return;
 }else if(equal(method,"name")||(!*method&&!*xs&&!*ys)){
  if(!namedPoint(label,&y,&x)){configError=1;return;}
 }else{
  y=parseCoord(ys);x=parseCoord(xs);
  if(!*label)add(label,"自定坐标");
 }
 if(!validPoint(y,x)||!*label||len(label)>60){configError=1;return;}
 ipOffered=0;add(place,label);
 if(x!=lon||y!=lat){lon=x;lat=y;resetPlace();cacheFeed(0,0);}
}
static void ipScreen(void){
 header("IP 定位","城市范围");
 if(ipState==IP_FOUND){
  txt(32,126,19,sub,"当前网络出口所在城市");
  txt(32,185,len(ipCity)>30?26:38,fg,ipCity);
  char y[16],x[16];coord(y,ipLat);coord(x,ipLon);
  txt(32,245,21,sub,y);txt(205,245,21,sub,x);
  txt(32,318,20,fg,"仅为城市参考点，代理或运营商可能影响结果。");
  txt(32,360,18,sub,"确认后将用此坐标向 Open-Meteo 查询天气。");
  buttons("使用城市","取消");hint(244,HACHI_DOWN,"校正区县");
 }else if(ipState==IP_BUSY||ipState==IP_PENDING){
  txt(32,168,26,fg,"正在通过公网 IP 查找城市");
  txt(32,228,19,sub,"ipwho.is 仅估算网络出口位置。");
  buttons("手选地区","取消");
 }else{
  txt(32,160,26,fg,ipState==IP_ABROAD?"当前网络出口在境外":"暂时无法识别城市");
  txt(32,226,19,sub,lat?"已保留原所在地，可手动选择区县。":"可以手动选择省、市和区县。");
  txt(32,318,18,sub,"稍后可在设置中重新定位。");
  buttons("手选地区","取消");
 }
}
// Start the manual editor in the detected city. Never apply a district until Save.
static void refineCity(void){
 cancelIP();go(LOCATION);
 for(unsigned i=0;i<sizeof(lc)/sizeof(lc[0]);i++){
  int n=prefix(ipCity,lc[i].name);
  if(!n||(ipCity[n]&&!equal(ipCity+n,"市")))continue;
  int p=0;while(lp[p+1].start<=i)p++;
  li[0]=p;li[1]=i-lp[p].start;li[2]=0;lr=2;lookupLoc();return;
 }
}
