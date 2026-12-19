#include "src/model.h"
#include "src/sprites.h"
static int len(const char*s){int n=0;while(s[n])n++;return n;}
static void txt(int x,int y,int size,int c,const char*s){int n=len(s);if(n>0&&n<128)hachi_text(x,y-size/2,size,c,s,n);}
static int tempValue(int t){return fahrenheit&&t!=NA?32+(t*9+(t<0?-2:2))/5:t;}
static void num(int x,int y,int size,int c,int v,const char*u){
 if(v==NA){txt(x,y,size,c,"--");return;}
 if((unsigned char)u[0]==0xc2)v=tempValue(v);
 char b[42];int n=20;b[n]=0;
 for(int a=v<0?-v:v;;){b[--n]='0'+a%10;a/=10;if(!a)break;}
 if(v<0)b[--n]='-';
 if((unsigned char)u[0]==0xc2&&(unsigned char)u[1]==0xb0){
  int a=x+((20-n)*size*63+50)/100;
  pic(Idegree3,a+4,y-size/3,c,c);
  if(u[2])txt(a+10,y,size,c,fahrenheit?"F":u+2);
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
static void hintc(int x,int key,const char*action,int ink,int accent,int back){
 if(key==HACHI_A||key==HACHI_B){
  txt(x,447,17,accent,key==HACHI_A?DOT_KEY_A:DOT_KEY_B);x+=50;
 }else{
  picBg(Iarrow0+key-HACHI_LEFT,x+10,447,accent,accent,back);x+=32;
 }
 txt(x,447,20,ink,action);
}
static void hint(int x,int key,const char*action){hintc(x,key,action,fg,red,bg);}
static int hotBar(int x0,int x1){return pointer.active&&pointer.id==HIT_BAR&&pointer.x0>=x0&&pointer.x0<x1;}
static void navItem(int x0,int w,int hx,int key,const char*label){
 if(hotBar(x0,x0+w)){hachi_rect(x0,418,w,62,red);hintc(hx,key,label,bg,bg,red);}
 else hint(hx,key,label);
}
static int hourFromDx(int dx){
 // Content follows the finger: dragging right reveals earlier hours.
 int d=dx>=0?-((dx+43)/86):((-dx+43)/86);
 int v=(hourBase+d)%24;if(v<0)v+=24;return v;
}
static int hourIndex(void){
 return pointer.active&&pointer.id==HIT_HOUR&&pointer.dragging?hourFromDx(pointer.dx):sel;
}
static void buttons(const char*a,const char*b){
 rule(417);navItem(0,320,28,HACHI_A,a);navItem(320,320,510,HACHI_B,b);
}
static void homeNav(void){
 rule(417);
 navItem(0,160,44,HACHI_LEFT,"七日");
 navItem(160,160,204,HACHI_UP,"日月");
 navItem(320,160,364,HACHI_DOWN,"详情");
 navItem(480,160,514,HACHI_RIGHT,"逐小时");
}
static void forecastNav(void){
 rule(417);
 if(page==HOUR){
  navItem(0,213,62,HACHI_A,"主页");
  navItem(213,213,264,HACHI_LEFT,"前一小时");
  navItem(426,214,478,HACHI_RIGHT,"后一小时");
 }else{
  navItem(0,320,28,HACHI_A,"主页");
  navItem(320,320,518,HACHI_RIGHT,"主页");
 }
}
static void notice(const char*s,int key){
 rule(417);txt(28,447,19,fg,s);
 navItem(480,160,530,key,key==HACHI_RIGHT?"逐小时":"详情");
}
static void badge(void){}
#include "src/net.h"

#include "src/astro.h"
#include "src/ui.h"
#include "src/config.h"
void hachi_init(void){
 hachi_canvas640();emptyWeather();mode=hachi_load(0,0);motion=hachi_load(1,1);timeout=hachi_load(2,60);
 readConfig();configAt=5000;
}
static int hitAt(int x,int y){
 if((unsigned)x>=640||(unsigned)y>=480)return 0;
 if(y>=417)return HIT_BAR;
 if(page==SETTINGS&&!info){
  if(y>=83&&y<378)return HIT_ROW+(y-83)/59;
  return HIT_PAGE;
 }
 if(page==HOUR&&w.hour0>0&&x>=17&&x<620&&y>=120)return HIT_HOUR;
 return HIT_PAGE;
}
static int barKeyAt(int x){
 if(page==HOME){
  if(!lat)return x>=480?HACHI_B:0;
  const char*s=0;int nk=homeNotice(&s);
  if(nk)return x>=480?nk:0;
  return x<160?HACHI_LEFT:x<320?HACHI_UP:x<480?HACHI_DOWN:HACHI_RIGHT;
 }
 if(page==WEEK)return x<320?HACHI_A:HACHI_RIGHT;
 if(page==HOUR)return x<213?HACHI_A:x<426?HACHI_LEFT:HACHI_RIGHT;
 if(page==ASTRO)return x<320?HACHI_DOWN:HACHI_B;
 if(page==DETAIL)return x>=320?HACHI_UP:0;
 if(page==SETTINGS)return x<320?HACHI_A:HACHI_B;
 return 0;
}
static void swipeAct(int dir){
 if(page==HOME){
  if(!lat)return;
  if(dir==HACHI_LEFT)go(WEEK);
  else if(dir==HACHI_RIGHT)go(HOUR);
  else if(dir==HACHI_UP)go(ASTRO);
  else if(dir==HACHI_DOWN)go(DETAIL);
 }else if(page==WEEK&&dir==HACHI_RIGHT)go(HOME);
 else if(page==HOUR&&dir==HACHI_LEFT)go(HOME);
 else if(page==ASTRO&&dir==HACHI_DOWN)go(HOME);
 else if(page==DETAIL&&dir==HACHI_UP)go(HOME);
}
static void keyAct(int k){
 if(page==SETTINGS){
  if(info){info=0;return;}
  if(k==6){go(HOME);return;}
  if(k==3||k==4){sel=(sel+(k==3?4:1))%5;return;}
  int d=k==1?-1:1;
  if(sel==0){mode=(mode+3+d)%3;hachi_save(0,mode);putField(2,mode==1?"light":mode==2?"dark":"auto");}
  else if(sel==1){motion=!motion;hachi_save(1,motion);putField(7,motion?(fahrenheit?"fahrenheit":""):(fahrenheit?"still,fahrenheit":"still"));}
  else if(sel==2){timeout=d>0?(timeout==60?180:timeout==180?0:timeout==0?30:60):(timeout==60?30:timeout==30?0:timeout==0?180:60);hachi_save(2,timeout);putField(3,timeout==60?"60":timeout==30?"30":timeout==180?"180":"0");}
  else if(sel==3){if(lat&&elapsed>=refreshAt){refreshAt=elapsed+60000;for(int i=0;i<3;i++)due[i]=0;go(HOME);}}
  else info=1;
  return;
 }
 if(k==6){go(SETTINGS);return;}
 if(page==HOME&&!lat)return;
 if(k==5){go(HOME);return;}
 if(page==HOME){if(k==1)go(WEEK);else if(k==2)go(HOUR);else if(k==3)go(ASTRO);else if(k==4)go(DETAIL);return;}
 if(page==HOUR&&k<=2){sel=(sel+(k==1?23:1))%24;return;}
 if(page==WEEK){if(k==2)go(HOME);return;}
 if(page==ASTRO){if(k==4)go(HOME);return;}
 if(page==DETAIL){if(k==3)go(HOME);return;}
}
static void touchTap(void){
 if(page==SETTINGS){
  if(info){info=0;return;}
  if(pointer.id>=HIT_ROW&&pointer.id<HIT_ROW+5){sel=pointer.id-HIT_ROW;keyAct(HACHI_A);return;}
 }
 if(pointer.id==HIT_BAR){int k=barKeyAt(pointer.x0);if(k)keyAct(k);return;}
 if(page==HOUR&&pointer.id==HIT_HOUR){
  int first=ulim(sel-3,0,17),j=(pointer.x-17)/86;
  if(j<0)j=0;if(j>6)j=6;
  sel=first+j;
 }
}
static void settings(void){
 header("设置","Dotmos");
 if(info){
 txt(32,115,23,fg,"Open-Meteo  /  CAMS");txt(32,164,19,sub,"个人非商业使用 / CC BY 4.0");
 txt(32,215,19,sub,"实况和趋势为模型数据，颗粒物为预估值。");
 txt(32,265,19,sub,"电脑端组件详情填写地区与经纬度。");
 txt(32,315,19,sub,"预警与分钟级降水未接入；AQI 按国标由模型浓度估算。");
 txt(32,368,20,fg,configError?"所在地配置无效":!lat?"未设置所在地":offline?"当前无法访问天气服务":w.stamp?"天气数据已接收":"等待数据");
 if(airPartial)txt(32,400,18,sub,"部分空气污染物缺测，AQI 由其余项估算");
 rule(417);navItem(0,640,28,HACHI_B,"返回");return;}
 const char*titles[]={"外观模式","场景微动","自动返回","立即刷新","数据状态"};
 const char*values[]={mode==0?"自动":mode==1?"浅色":"深色",motion?"开启":"关闭",timeout==60?"60 秒":timeout==30?"30 秒":timeout==180?"3 分钟":"关闭",!lat?"未设置":elapsed<refreshAt?"已请求":"重新获取",configError?"所在地配置无效":!lat?"未设置所在地":offline?"连接失败":w.stamp?"已获取":"等待数据"};
 for(int j=0;j<5;j++){
 int y=112+j*59,c=j==sel?red:sub;
 if(sel==j)hachi_rect(28,y-20,4,40,red);
 txt(45,y,21,fg,titles[j]);txt(315,y,len(values[j])>36?15:20,c,values[j]);txt(586,y,22,c,">");}
 buttons("确认","返回");
}
void hachi_event(int type,int a,int b){
 if(type==HACHI_KEY_DOWN){if(a<1||a>6)return;}
 else if(type!=HACHI_TOUCH_DOWN&&type!=HACHI_TOUCH_MOVE&&type!=HACHI_TOUCH_UP&&type!=HACHI_TOUCH_CANCEL)return;
 idle=0;
 int hit=0;
 if(type==HACHI_TOUCH_DOWN||type==HACHI_TOUCH_MOVE||type==HACHI_TOUCH_UP)hit=hitAt(a,b);
 int act=hachi_input_event(&pointer,type,a,b,hit);
 if(act==HACHI_INPUT_KEY){keyAct(pointer.key);return;}
 if(act==HACHI_INPUT_PRESS){if(page==HOUR&&pointer.id==HIT_HOUR)hourBase=sel;return;}
 if(act==HACHI_INPUT_DROP){if(page==HOUR&&pointer.id==HIT_HOUR)sel=hourFromDx(pointer.dx);return;}
 if(act==HACHI_INPUT_TAP){touchTap();return;}
 if(act==HACHI_INPUT_SWIPE)swipeAct(pointer.direction);
}
void hachi_frame(int ms){
 ms&=65535;hachi_input_tick(&pointer,ms);elapsed+=ms;if(age<1000)age+=ms;if(idle<200000)idle+=ms;
 if(elapsed>1500000000){elapsed=refreshAt=configAt=pollAt=0;req=0;for(int i=0;i<3;i++)due[i]=0;}
 if(idle>=timeout*1000&&timeout&&!pointer.active&&page>HOME&&page<SETTINGS)go(HOME);
 int check=elapsed>=configAt;
 if(migrate){upgradeConfig();check=1;}
 else if(check){readConfig();configAt=elapsed+5000;}
 if(!lat&&page>HOME&&page<SETTINGS)go(HOME);
 hachi_snapshot_t tm;
 if(hachi_clock_read(0,&tm)>0)now=(int)(tm.time_ms/60000)+480;
 if(!check){network();}
 
 if(now&&airStamp&&now-airStamp>120){w.pm25=w.pm10=w.aqi=NA;airPartial=0;}
 if(now&&w.hour0&&now-w.hour0>=120)w.hour0=0;
 if(now&&w.day0&&now/1440!=w.day0/1440){w.day0=0;w.d[0].lo=w.d[0].hi=w.d[0].pop=w.d[0].sunrise=w.d[0].sunset=NA;if(!failed[0]&&due[0]>elapsed+60000)due[0]=elapsed+60000;}
 int t=now%1440,s=w.d[0].sunrise,e=w.d[0].sunset;
 if(s<0||e<=s){s=360;e=1080;}
 theme=!now?3:t<s-30?3:t<s+30?0:t<e-30?1:t<e+30?2:3;
 int pal=mode?mode==1?1:3:theme;
 int colors[][5]={{0xffe1c8,0x302129,0xc13b19,0x704c42,0xd9b49c},{0xf4f3ee,0x17181b,0xd82c1b,0x555659,0xc5c6c8},{0x342133,0xffe7cd,0xff815e,0xd3b8aa,0x665061},{0x101217,0xf3f4f6,0xff594a,0xb6b7ba,0x393b40}};
 int*c=colors[pal];bg=c[0]&0xf8fcf8;fg=c[1];red=c[2];sub=c[3];line=c[4];hachi_rect(0,0,640,480,bg);
 if(page==HOME&&!lat){header("点阵气象站","Dotmos");symbol(320,175,2,1);txt(200,308,24,fg,configError?"所在地配置无效":"请到电脑端设置所在地");txt(194,361,18,sub,configError?"请检查地区名称和经纬度":"组件详情填写地区名称和经纬度");rule(417);txt(28,447,19,fg,configError?"电脑端配置有误":"等待电脑端配置");navItem(480,160,510,HACHI_B,"设置");}
 else if(page==SETTINGS)settings();
 else if(page==ASTRO)astroUI();
 else weatherUI();
}
