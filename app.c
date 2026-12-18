#include "model.h"
#include "sprites.h"
static int len(const char*s){int n=0;while(s[n])n++;return n;}
static void txt(int x,int y,int size,int c,const char*s){int n=len(s);if(n>0&&n<128)hachi_text(x,y-size/2,size,c,s,n);}
static void num(int x,int y,int size,int c,int v,const char*u){
 if(v==NA){txt(x,y,size,c,"--");return;}
 char b[42];int n=20;b[n]=0;
 for(int a=v<0?-v:v;;){b[--n]='0'+a%10;a/=10;if(!a)break;}
 if(v<0)b[--n]='-';
 if((unsigned char)u[0]==0xc2&&(unsigned char)u[1]==0xb0){
  int a=x+((20-n)*size*63+50)/100;
  pic(Idegree3,a+4,y-size/3,c,c);
  if(u[2])txt(a+10,y,size,c,u+2);
  txt(x,y,size,c,b+n);return;
 }
 int j=20;while(*u&&j<41)b[j++]=*u++;b[j]=0;txt(x,y,size,c,b+n);
}
static void hm(int x,int y,int size,int c,int m){
 if(m<0){txt(x,y,size,c,"--:--");return;}m%=1440;
 char b[]={'0'+m/600,'0'+m/60%10,':','0'+m%60/10,'0'+m%10,0};txt(x,y,size,c,b);
}
static void dot(int x,int y,int r,int c){
 if(r>=1&&r<=7)pic(Idot1+r-1,x,y,c,c);
}
static void rule(int y){hachi_rect(28,y,584,1,line);}
static void header(const char*t,const char*s){
 dot(35,34,6,red);txt(54,34,24,fg,t);int width=0;
 for(const unsigned char*p=(const unsigned char*)s;*p;p++)width+=*p<128?11:*p>=192?19:0;
 txt(width>335?280:611-width,34,width>330?14:19,sub,s);rule(65);
}
// One 60px strip. Use the same directional icons throughout the component.
static void hint(int x,int key,const char*action){
 if(key==HACHI_A||key==HACHI_B){
  txt(x,447,17,red,key==HACHI_A?DOT_KEY_A:DOT_KEY_B);x+=50;
 }else{
  pic(Iarrow0+key-HACHI_LEFT,x+10,447,red,red);x+=32;
 }
 txt(x,447,20,fg,action);
}
static void buttons(const char*a,const char*b){
 rule(417);hint(28,HACHI_A,a);hint(510,HACHI_B,b);
}
static void homeNav(void){
 rule(417);hint(28,HACHI_LEFT,"日月");hint(198,HACHI_UP,"预警");
 hint(368,HACHI_DOWN,"详情");hint(539,HACHI_RIGHT,"预报");
}
static void forecastNav(void){
 rule(417);
 if(page==HOUR){
  hint(28,HACHI_LEFT,"前一小时");hint(195,HACHI_UP,"七日");
  hint(354,HACHI_DOWN,"降水");hint(499,HACHI_RIGHT,"后一小时");
 }else{
  hint(28,HACHI_A,"主页");
  hint(235,HACHI_UP,page==WEEK?"降水":"逐小时");
  hint(518,HACHI_DOWN,page==WEEK?"逐小时":"七日");
 }
}
static void notice(const char*s,int key){
 rule(417);txt(28,447,19,fg,s);
 hint(530,key,key==HACHI_RIGHT?"预报":"详情");
}
static void badge(void){}
#include "net.h"

#include "astro.h"
#include "ui.h"
#include "location.h"
static int mode,idle,timeout,configAt,refreshAt,configError,info;
static void go(int p){page=p;sel=age=idle=info=0;if(p==LOCATION)locationInit();}
static void resetPlace(void){
 emptyWeather();req=0;offline=0;
 for(int i=0;i<3;i++){due[i]=failed[i]=0;cacheFeed(i,0);}
}
static void readConfig(void){
 char buf[96];int n=hachi_credential_read(0,buf,95);if(n<=0)return;
 buf[n]=0;int j=0;while(buf[j]&&buf[j]!=',')j++;
 if(!j||j>60||!buf[j]){configError=1;return;}
 const char*s=buf+j+1;int y=decimal(&s,10000);if(*s!=','){configError=1;return;}
 s++;int x=decimal(&s,10000);
 if(*s||x<730000||x>1360000||y<30000||y>540000){configError=1;return;}
 configError=0;for(int i=0;i<j;i++)place[i]=buf[i];place[j]=0;
 if(x!=lon||y!=lat){lon=x;lat=y;resetPlace();}
}
static void saveLocation(void){
 char buf[100];char*s=add(buf,place);*s++=',';s=coord(s,lat);*s++=',';s=coord(s,lon);
 configError=hachi_credential_write(0,buf,s-buf)!=0;resetPlace();
}
void hachi_init(void){
 hachi_canvas640();emptyWeather();mode=hachi_load(0,0);motion=hachi_load(1,1);timeout=hachi_load(2,60);
 readConfig();configAt=5000;
}
static void settings(void){
 header("设置","Dotmos");
 if(info){
 txt(32,115,23,fg,"Open-Meteo  /  CAMS");txt(32,164,19,sub,"个人非商业使用 / CC BY 4.0");
 txt(32,215,19,sub,"实况和趋势为模型数据，颗粒物为预估值。");
 txt(32,265,19,sub,"经纬度会发送给天气服务。");
 txt(32,315,19,sub,"免密钥版无预警、分钟降水和中国 AQI。");
 txt(32,368,20,fg,configError?"请检查所在地配置":offline?"当前无法访问天气服务":w.stamp?"天气数据已接收":"等待数据");
 rule(417);hint(28,HACHI_B,"返回");return;}
 const char*titles[]={"所在地","天气服务","外观模式","场景微动","自动返回","立即刷新","数据状态"};
 const char*values[]={lat?place:"选择地区","Open-Meteo",mode==0?"自动":mode==1?"浅色":"深色",motion?"开启":"关闭",timeout==60?"60 秒":timeout==30?"30 秒":timeout==180?"3 分钟":"关闭",elapsed<refreshAt?"已请求":"重新获取",configError?"配置异常":offline?"连接失败":w.stamp?"已获取":"等待数据"};
 for(int j=0;j<7;j++){
 int y=94+j*49,c=j==sel?red:sub;
 if(sel==j)hachi_rect(28,y-20,4,40,red);
 txt(45,y,21,fg,titles[j]);txt(315,y,len(values[j])>36?15:20,c,values[j]);txt(586,y,22,c,">");}
 buttons("确认","返回");
}
void hachi_event(int type,int k,int b){
 (void)b;if(type!=HACHI_KEY_DOWN||k<1||k>6)return;idle=0;
 if(page==LOCATION){int r=locationKey(k);if(r==1){saveLocation();go(HOME);}if(r<0)go(SETTINGS);return;}
 if(page==SETTINGS){
 if(info){info=0;return;}
 if(k==6){go(HOME);return;}
 if(k==3||k==4){sel=(sel+(k==3?6:1))%7;return;}
 int d=k==1?-1:1;
 if(sel==0)go(LOCATION);
 else if(sel==2){mode=(mode+3+d)%3;hachi_save(0,mode);}
 else if(sel==3){motion=!motion;hachi_save(1,motion);}
 else if(sel==4){timeout=d>0?(timeout==60?180:timeout==180?0:timeout==0?30:60):(timeout==60?30:timeout==30?0:timeout==0?180:60);hachi_save(2,timeout);}
 else if(sel==5){if(!lat)go(LOCATION);else if(elapsed>=refreshAt){refreshAt=elapsed+60000;for(int i=0;i<3;i++)due[i]=0;go(HOME);}}
 else info=1;
 return;}
 if(k==6){go(SETTINGS);return;}
 if(k==5){go(page==HOME&&!lat?LOCATION:HOME);return;}
 if(page==HOME&&!lat){go(LOCATION);return;}
 if(page==HOME){go(k==1?ASTRO:k==2?WEEK:k==3?ALERT:DETAIL);return;}
 if(page==HOUR&&k<=2){sel=(sel+(k==1?23:1))%24;return;}
 if(page>=WEEK&&page<=RAIN&&(k==3||k==4)){go(WEEK+(page-WEEK+(k==3?2:1))%3);return;}
 go(HOME);
}
void hachi_frame(int ms){
 ms&=65535;elapsed+=ms;if(age<1000)age+=ms;if(idle<200000)idle+=ms;
 if(elapsed>1500000000){elapsed=refreshAt=configAt=pollAt=0;req=0;for(int i=0;i<3;i++)due[i]=0;}
 if(idle>=timeout*1000&&timeout&&page>HOME&&page<SETTINGS)go(HOME);
 if(elapsed>=configAt&&page!=LOCATION){readConfig();configAt=elapsed+5000;}
 hachi_snapshot_t tm;
 if(hachi_clock_read(0,&tm)>0)now=(int)(tm.time_ms/60000)+480;
 network();
 
 if(now&&airStamp&&now-airStamp>120)w.pm25=w.pm10=NA;
 if(now&&w.hour0&&now-w.hour0>=120)w.hour0=0;
 if(now&&w.day0&&now/1440!=w.day0/1440){w.day0=0;w.d[0].lo=w.d[0].hi=w.d[0].pop=w.d[0].sunrise=w.d[0].sunset=NA;if(!failed[0]&&due[0]>elapsed+60000)due[0]=elapsed+60000;}
 int t=now%1440,s=w.d[0].sunrise,e=w.d[0].sunset;
 if(s<0||e<=s){s=360;e=1080;}
 theme=!now?3:t<s-30?3:t<s+30?0:t<e-30?1:t<e+30?2:3;
 int pal=mode?mode==1?1:3:theme;
 int colors[][5]={{0xffe1c8,0x302129,0xc13b19,0x704c42,0xd9b49c},{0xf4f3ee,0x17181b,0xd82c1b,0x555659,0xc5c6c8},{0x342133,0xffe7cd,0xff815e,0xd3b8aa,0x665061},{0x101217,0xf3f4f6,0xff594a,0xb6b7ba,0x393b40}};
 int*c=colors[pal];bg=c[0]&0xf8fcf8;fg=c[1];red=c[2];sub=c[3];line=c[4];hachi_rect(0,0,640,480,bg);
 if(page==HOME&&!lat){header("点阵气象站","Dotmos");symbol(320,175,2,1);txt(210,308,24,fg,configError?"请检查地区配置":"请先设置所在地");txt(88,361,18,sub,"坐标将发送至 Open-Meteo，供个人非商业使用");buttons("选择地区","设置");}
 else if(page==ALERT){header("气象预警",place);txt(176,210,24,fg,"预警数据暂不可用");txt(112,267,19,sub,"免密钥版未接入当地预警，请查看手机");buttons("主页","设置");}
 else if(page==SETTINGS)settings();
 else if(page==LOCATION)locationUI();
 else if(page==ASTRO)astroUI();
 else weatherUI();
}
