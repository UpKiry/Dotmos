static void badge(void);
// Dotmos forecast views. Inputs use China civil time, WMO codes and metric units.
static int uabs(int x){return x<0?-x:x;}
static int ulim(int x,int lo,int hi){return x<lo?lo:x>hi?hi:x;}
static int tint(int c){
    if(!motion || age>=180) return c;
    int f=1+age/45;
    return ((((c&0xff00ff)*f+(bg&0xff00ff)*(4-f))>>2)&0xff00ff) |
           ((((c&0xff00)*f+(bg&0xff00)*(4-f))>>2)&0xff00);
}
static int sky(int c){
    if(c<0 || c>99) return 0;
    if(c<2) return 1;
    if(c<4) return 2;
    if(c<50) return 3;
    if((c>=70&&c<=79)||c==85||c==86) return 4;
    return c>=95?6:5;
}
static const char*condition(int c){
    static const char *labels[]={"未知","晴","多云","雾","雪","雨","雷雨"};
    if(c==3)return "阴";
    if(c==1)return "少云";
    if(c==65||c==82)return "大雨";
    if(c==61||c==80)return "小雨";
    return labels[sky(c)];
}
static void symbol(int x,int y,int code,int big){
    int k=sky(code),s=big?10:3,r=big?4:1;
    int ink=tint(fg),accent=tint(red),tick=motion?elapsed/300:0;
    if(!big&&k){pic(Imini1+k-1,x,y,ink,accent);return;}
    if(!k){for(int n=-1;n<=1;n++)dot(x+n*s*3,y,r,sub);return;}
    if(k==1){
        int moon=big && theme==3;
        int horizon=big&&(theme==0||theme==2);
        if(horizon)y+=16;
        int phase=moon&&now>0?((now-15786854)%42524+42524+2658)%42524*8/42524:2;
        if(moon)moonDisk(phase,x,y,ink);else pic(Isun0+horizon,x,y,accent,line);
        if(horizon){
            hachi_rect(x-110,y+14,220,2,ink);
            for(int b=0;b<4;b++)for(int a=b-5;a<=5-b;a++)dot(x+a*7,y+25+b*10,2,accent);
            return;
        }
        if(big)for(int j=0;j<16;j++){
            static const int dx[]={10,9,7,4,0,-4,-7,-9,-10,-9,-7,-4,0,4,7,9};
            int a=dx[j],b=dx[(j+4)%16];
            if(moon){if(j%3==0)dot(x+a*10,y+b*9,1+((tick/4+j)%3==0),ink);}
            else for(int m=9;m<11;m++)dot(x+a*m,y+b*m,2,m==10&&tick%8<3?sub:ink);
        }
        return;
    }
    x+=big?uabs(tick%14-7)-3:0;
    if(k!=2)y-=s*2;
    pic(Icloud,x,y-13,ink,line);
    if(k==2){
        if(big&&theme==3){for(int j=0;j<5;j++)dot(x-88+j*41,y+(j%2?57:-79),1+((tick/4+j)%3==0),ink);}
        return;
    }
    if(k==3){
        for(int j=0;j<2;j++)for(int i=-6;i<=6;i++)dot(x+i*s+j*s,y+(5+j*2)*s,r,sub);
        return;
    }
    for(int j=-2;j<=2;j++){
        int dy=big?(tick+2*j+5)%4:0;
        if(k==6 && !j) continue;
        for(int n=0;n<(k==4?1:3);n++)
            dot(x+3*j*s-(n*s)/2,y+(5+n+dy)*s,r,k==4?ink:accent);
    }
    if(k==6)for(int n=0;n<6;n++)dot(x+(2-n%3)*s/2,y+(4+n)*s,r,accent);
}
static void largeTemp(int value){
    value=tempValue(value);
    if(value>=100){num(35,158,48,fg,value,"");pic(Idegree5,143,140,fg,fg);txt(152,151,32,fg,"F");return;}
    static const unsigned char font[][9]={
        {62,99,99,99,99,99,99,99,62},{12,28,60,12,12,12,12,12,63},
        {62,99,3,3,14,56,96,96,127},{126,3,3,3,62,3,3,3,126},
        {6,14,30,54,102,127,6,6,6},{127,96,96,96,126,3,3,99,62},
        {30,48,96,96,126,99,99,99,62},{127,3,6,12,24,24,24,24,24},
        {62,99,99,99,62,99,99,99,62},{62,99,99,99,63,3,3,6,60},
        {0,0,0,0,127,0,0,0,0}};
    int val=ulim(uabs(value),0,99),digits=value==NA?2:(val>=10?2:1)+(value<0);
    int x=36;
    for(int j=0;j<digits;j++){
        int d=value==NA||(!j&&value<0)?10:(j+1==digits?val%10:val/10);
        if(d==10&&value!=NA){for(int a=0;a<4;a++)paint(Iminus,a,fg);drawArt(Iminus,x+18,156);x+=54;continue;}
        for(int b=0;b<9;b++){
            for(int a=0;a<7;a++)paint(Idigit,a,(font[d][b]&(64>>a))?fg:line);
            drawArt(Idigit,x+42,100+14*b);
        }
        x+=112;
    }
    pic(Idegree5,x+4,103,fg,fg);txt(x+13,113,32,fg,fahrenheit?"F":"C");
}
static const char*airgrade(int a){
    return a<0?"":a<=50?"优":a<=100?"良":a<=150?"轻度":a<=200?"中度":a<=300?"重度":"严重";
}
static int airink(int a){return a<=100?fg:a<=150?0xfa9132:a<=200?red:a<=300?0xb568dd:0xae324a;}
static const char*uvgrade(int u){return u<0?"":u<=2?"弱":u<=5?"中":u<=7?"强":u<=10?"很强":"极强";}
static void mainWeather(void){
    dot(34,35,6,red);
    txt(51,34,len(place)>51?16:20,fg,*place?place:"设置所在地");
    badge();
    txt(454,34,18,sub,theme==0?"清晨":theme==1?"白天":theme==2?"黄昏":"夜间");
    if(now>0)hm(515,34,22,fg,now%1440);else txt(515,34,20,fg,"--:--");
    rule(65); rule(280);
    largeTemp(w.temp);
    symbol(478,171,w.code,1);
    txt(29,248,23,fg,condition(w.code));txt(92,248,19,sub,"今日");
    num(142,248,20,fg,w.d[0].lo,"°");txt(202,248,18,sub,"~");num(225,248,20,fg,w.d[0].hi,"°");
    for(int i=0;i<4;i++){
        int x=29+150*i,v=i==0?w.hum:i==1?w.d[0].pop:i==2?w.pm25:w.uv;
        int ink=i==3&&v>=6?red:fg;
        txt(x,307,19,sub,i==0?"湿度":i==1?"今日降水":i==2?"PM2.5":"紫外线");
        num(x,349,i==2?26:32,fg,v,i<2?"%":"");
        if(i==2&&v>=0)pic(IpmUnit,x+99,350,ink,ink);
        if(i==3&&v>=0)txt(x+49,351,18,ink,uvgrade(v));
        int count=v<0?0:15*v/(i==2?250:i==3?12:100);
        for(int j=0;j<15;j++)paint(Igauge,j,j<count?ink:line);
        drawArt(Igauge,x+59,390);
    }
    if(offline||!w.stamp||(now>0&&now-w.stamp>30)){
        rule(417);hint(510,HACHI_B,"设置");txt(28,447,19,fg,!w.stamp?(offline?"天气暂不可用":"正在获取天气"):offline?"离线   上次更新":"上次更新");
        if(w.stamp>0){hm(213,447,19,sub,w.stamp%1440);if(now/1440>w.stamp/1440)num(302,447,16,sub,now/1440-w.stamp/1440," 天前");}
    }else if(w.hour0>0&&w.h[1].pop>=70)notice("下一小时降水概率较高",HACHI_RIGHT);
    else if(w.d[1].hi!=NA&&w.d[0].hi!=NA&&w.d[0].hi-w.d[1].hi>=8)notice("明日明显降温",HACHI_RIGHT);
    else if(w.d[0].hi>=35)notice("今日高温",HACHI_DOWN);
    else if(w.wind>=39)notice("当前风力较强",HACHI_DOWN);
    else if(w.d[0].lo!=NA&&w.d[0].lo<=-5)notice("今日气温偏低",HACHI_RIGHT);
    else if(w.uv>=8)notice("紫外线很强",HACHI_DOWN);
    else homeNav();
}
static void weekUI(void){
    header("七日预报",place);
    int low=200,high=-200;
    for(int j=0;j<7;j++){
        Day*d=w.d+j;
        if(d->lo!=NA&&d->lo<low)low=d->lo;
        if(d->hi!=NA&&d->hi>high)high=d->hi;
    }
    int diff=high>low?high-low:1;
    static const char*week[]={"周四","周五","周六","周日","周一","周二","周三"};
    for(int j=0;j<7;j++){
        int y=94+j*49,days=(w.day0>0?w.day0:now)/1440+j;
        Day*d=w.d+j;
        int ink=d->hi>=35?red:j&&d->hi!=NA&&w.d[j-1].hi!=NA&&w.d[j-1].hi-d->hi>=8?0x4299e1:fg;
        const char *wk=j?week[days%7]:"今天";
        // Gregorian month/day from epoch days.
        int z=(days+719468)%146097;
        int yr=(z-z/1460+z/36524-z/146096)/365;
        int doy=z-(365*yr+yr/4-yr/100),mp=(5*doy+2)/153;
        int dd=doy-(153*mp+2)/5+1,mm=mp<10?mp+3:mp-9;
        char date[]={48+mm/10,48+mm%10,'/',48+dd/10,48+dd%10,0};
        char row[24];add(add(add(row,wk),"  "),date);txt(28,y,17,fg,row);
        symbol(164,y,d->code,0);
        num(201,y,17,sub,d->pop,"%");num(275,y,19,sub,d->lo,"°");
        int a=(d->lo-low)*20/diff,b=(d->hi-low)*20/diff;
        for(int n=0;n<21;n++)paint(Istrip,n,d->lo!=NA&&a<=n&&n<=b?tint(ink):line);drawArt(Istrip,441,y);
        if(!j && w.temp!=NA&&high>=low)dot(341+ulim((w.temp-low)*200/diff,0,200),y,5,red);
        num(563,y,19,ink,d->hi,"°");
        if(j<6)rule(y+24);
    }
    forecastNav();
}
static void rainNum(int x,int y,int size,int val){
    if(val<0){txt(x,y,size,fg,"-- mm");return;}
    char suffix[]={'.',48+val%10,' ','m','m',0};
    num(x,y,size,fg,val/10,suffix);
}
static void hourUI(void){
    header("逐小时预报",place);
    int index=ulim(sel,0,23),first=ulim(index-3,0,17);
    Day*d=w.h+index;
    hm(28,102,25,red,(w.hour0+index*60)%1440);
    txt(137,102,21,fg,condition(d->code));num(200,102,21,fg,d->temp,"°C");
    txt(295,102,18,sub,"降水概率");num(383,102,19,fg,d->pop,"%");
    rainNum(496,102,19,d->rain);
    int high=-200,low=200,peak=1;
    for(int j=0;j<7;j++){
        d=w.h+first+j;
        if(d->temp>high)high=d->temp;
        if(d->temp!=NA&&d->temp<low)low=d->temp;
        if(d->rain>peak)peak=d->rain;
    }
    int prev=0;
    for(int j=0;j<7;j++){
        int i=first+j,x=60+j*86,c=i==index?red:fg;
        d=w.h+i;
        int y=d->temp==NA?0:high==low?205:159+88*(high-d->temp)/(high-low);
        if(index==i)hachi_rect(x,136,1,214,line);
        if(y&&prev)for(int k=1;k<=10;k++)dot(x-86+86*k/11,prev+(y-prev)*k/11,2,tint(sub));
        if(y)dot(x,y,i==index?7:5,tint(c));
        num(x-19,y?y-22:204,19,c,d->temp,"°");
        prev=y;
        symbol(x,279,d->code,0);
        if(d->rain>0){int bars=1+5*d->rain/peak;pic(Ibar0+bars,x,349-7*bars/2,tint(c),line);}
        num(x-17,363,16,c,d->pop,"%");
        num(x-19,391,17,c,((w.hour0/60+i)%24),"时");
    }
    forecastNav();
}
static void rainUI(void){
    header("降水趋势","未来 24 小时");
    int peak=1,total=0,maxP=NA;
    for(int j=0;j<24;j++){
        Day*d=w.h+j;
        if(d->pop>maxP)maxP=d->pop;
        if(d->rain>peak)peak=d->rain;
        if(d->rain<0)total=NA;else if(total>=0)total+=d->rain;
    }
    txt(28,106,23,fg,"预计累计降水量");rainNum(408,106,28,total);
    txt(28,161,18,sub,"每小时最大降水量");
    int valid=0;for(int j=0;j<24;j++)if(w.h[j].rain>=0)valid=1;
    rainNum(408,161,18,valid?(total==0?0:peak):NA);
    for(int n=0;n<4;n++)rule(314-n*42);
    for(int j=0;j<24;j++){
        int x=45+j*24,v=w.h[j].rain;
        if(v<0)dot(x,302,2,sub);
        if(v>0){int bars=(v*18+peak-1)/peak;pic(Ibar0+bars,x,313-7*bars/2,tint(v==peak?red:fg),line);}
        if(j%3==0)num(x-14,337,16,sub,(w.hour0/60+j)%24,"时");
    }
    rule(360);
    txt(29,389,20,sub,"最高降水概率");num(495,389,23,fg,maxP,"%");
    forecastNav();
}
static void detailUI(void){
    header("气象详情",place);
    static const char*wind[]={"北风","东北风","东风","东南风","南风","西南风","西风","西北风"};
    const char*labels[]={"体感温度","相对湿度",w.dir<0?"风速":wind[((w.dir+22)/45)%8],"气压","能见度","紫外线","空气质量","PM2.5","PM10"};
    const char*unit[]={"°C","%"," km/h"," hPa",w.vis>=1000?" km":" m","","","",""};
    int val[]={w.feel,w.hum,w.wind,w.pressure,w.vis>=1000?w.vis/1000:w.vis,w.uv,w.aqi,w.pm25,w.pm10};
    for(int j=0;j<9;j++){
        int x=29+j%3*201,y=97+j/3*105;
        txt(x,y,19,sub,labels[j]);
        if(j>6&&val[j]>=0)pic(IpmUnit,x+95,y+40,sub,sub);
        num(x,y+40,j>6?20:26,j==5&&w.uv>=6?red:fg,val[j],unit[j]);
    }
    if(w.uv>=0)txt(502,242,20,fg,uvgrade(w.uv));
    if(w.aqi>=0)txt(97,347,18,airink(w.aqi),airgrade(w.aqi));
    rule(279);
    txt(30,389,16,sub,"颗粒物为模型估计值   /   暂无中国 AQI");
    rule(417);txt(28,447,18,sub,"更新时间");hint(510,HACHI_A,"主页");
    if(w.stamp>0)hm(132,447,18,sub,w.stamp%1440);
}
static void weatherUI(void){
    if(page==HOME){mainWeather();return;}
    if((page==WEEK&&w.day0<=0)||((page==HOUR||page==RAIN)&&w.hour0<=0)){
        header(page==WEEK?"七日预报":page==HOUR?"逐小时预报":"降水趋势",place);
        txt(213,235,23,sub,"预报数据暂不可用");forecastNav();return;
    }
    if(page==WEEK)weekUI();
    else if(page==HOUR)hourUI();
    else if(page==RAIN)rainUI();
    else detailUI();
}
