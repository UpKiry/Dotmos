// PC fields 0,2,3,5,6,7 and the weather snapshot in slot 1 share the host's eight slots.
static int migrate;
static int mode,idle,timeout,configAt,refreshAt,configError,info;
static void go(int p){hachi_input_cancel(&pointer);page=p;sel=age=idle=info=0;}
static void resetPlace(void){
 emptyWeather();req=0;offline=0;
 for(int i=0;i<3;i++)due[i]=failed[i]=0;
}
static int putField(int slot,const char*s){
 return *s?hachi_credential_write(slot,s,len(s)):hachi_credential_erase(slot);
}
static void writeLocation(void){
 char y[16],x[16];coord(y,lat);coord(x,lon);
 int err=putField(0,place);
 err|=putField(5,y);err|=putField(6,x);err|=putField(4,"coords");
 configError=err!=0;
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
static int hasOption(const char*s,const char*key){
 while(*s){int n=prefix(s,key);if(n&&(!s[n]||s[n]==','))return 1;
 while(*s&&*s!=',')s++;
 if(*s)s++;}
 return 0;
}
static void readConfig(void){
 char label[96],ys[18],xs[18],look[18],back[18],pref[32];
 readField(0,label,sizeof(label));
 readField(5,ys,sizeof(ys));readField(6,xs,sizeof(xs));
 readField(2,look,sizeof(look));readField(3,back,sizeof(back));readField(7,pref,sizeof(pref));
 if(*look)mode=equal(look,"dark")?2:equal(look,"light")?1:0;
 if(*back)timeout=equal(back,"0")?0:equal(back,"30")?30:equal(back,"180")?180:60;
 fahrenheit=hasOption(pref,"fahrenheit");
 if(*pref||*look||*back)motion=!hasOption(pref,"still");
 configError=0;
 if(!*label&&!*ys&&!*xs){
  // The computer cleared all three fields. Drop the runtime location so a
  // previous place is not silently kept until the next restart.
  if(lat||lon||*place){lat=lon=0;place[0]=0;resetPlace();}
  return;
 }
 int y=0,x=0;
 if(!*ys&&!*xs){
  // 1.0.x stored "name,lat,lon" in one slot. A label without coordinates
  // (for example an old 1.2 "地区名称" entry) is incomplete, not a guess.
  int j=0;while(label[j]&&label[j]!=',')j++;
  if(label[j]){
   label[j]=0;const char*s=label+j+1;
   y=decimal(&s,10000);
   if(*s==','){s++;x=decimal(&s,10000);if(*s)x=0;}
   if(validPoint(y,x)&&*label&&j<=60){
    add(place,label);lat=y;lon=x;resetPlace();migrate=1;return;
   }
  }
  configError=1;return;
 }
 y=parseCoord(ys);x=parseCoord(xs);
 if(!validPoint(y,x)||len(label)>60){configError=1;return;}
 if(!*label)add(label,"自定坐标");
 add(place,label);
 if(x!=lon||y!=lat){lon=x;lat=y;resetPlace();cacheFeed(0,0);}
}
