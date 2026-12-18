#include "generated/location_data.h"
static int fromPC;
static int li[3],lr,lg,ly,lx,lexact;
static const unsigned char *ldist;
static int lcity(void){return lp[li[0]].start+li[1];}
static void lookupLoc(void){
    int c=lcity();
    if(li[2]>=lc[c].count)li[2]=0;
    ldist=ld+lc[c].start;
    for(int j=0;j<li[2];j++)ldist+=5+len((const char*)ldist+4);
    ly=(ldist[0]+ldist[1]*256)*10;
    lx=730000+(ldist[2]+ldist[3]*256)*10;
    lexact=0;fromPC=0;
}
static void locationInit(void){
    int value=hachi_load(7,0);
    li[0]=value&63;
    if(li[0]>=(int)sizeof(lp)/(int)sizeof(lp[0])-1)li[0]=0;
    li[1]=(value>>6)&255;
    if(lcity()>=lp[li[0]+1].start)li[1]=0;
    li[2]=(value>>14)&255;
    lookupLoc();lr=0;lg=2;
    if(lat>0){
        const char*tail=place;
        for(const char*t=place;*t;t++)if(*t=='/')tail=t+1;
        const char*a=(const char*)ldist+4;
        while(*a&&*a==*tail){a++;tail++;}
        fromPC=*a||*tail;
    }
    if(lat>0 && lon>0 && (lat!=ly||lon!=lx)){ly=lat;lx=lon;lexact=1;}
}
static int lstep(void){int s=1;for(int i=0;i<lg;i++)s*=10;return s;}
static int locationKey(int k){
    if(k==HACHI_B)return -1;
    if(k==HACHI_A){
        lat=ly;lon=lx;
        if(fromPC)return 1;
        const char *city=lc[lcity()].name,*area=(const char*)ldist+4;
        int p=0;
        if(len(city)+len(area)<=26) {
            while(*city)place[p++]=*city++;
            place[p++]='/';
        }
        while(*area&&p<60)place[p++]=*area++;
        place[p]=0;
        hachi_save(7,li[0]+64*li[1]+16384*li[2]);return 1;
    }
    int n=lexact?7:4;
    if(k==HACHI_UP||k==HACHI_DOWN)lr=(lr+n+(k==HACHI_UP?-1:1))%n;
    if(k==HACHI_LEFT||k==HACHI_RIGHT){
        int d=k==HACHI_LEFT?-1:1;
        if(lr<3){
            int count=lr==0?(int)(sizeof(lp)/(int)sizeof(lp[0]))-1:lr==1?lp[li[0]+1].start-lp[li[0]].start:lc[lcity()].count;
            li[lr]=(li[lr]+count+d)%count;
            for(int j=lr+1;j<3;j++)li[j]=0;
            lookupLoc();
        }else if(lr==3){if(lexact)lookupLoc();else lexact=1;}
        else if(lr==6)lg=(lg+d+6)%6;
        else if(lr==4){int y=ly+d*lstep();if(y>=30000&&y<=540000)ly=y;}
        else {int x=lx+d*lstep();if(x>=730000&&x<=1360000)lx=x;}
    }
    return 0;
}
static void locCoord(char *out,int value){
    int i=0;
    if(value>=1000000)out[i++]='1';
    out[i++]='0'+value/100000%10;out[i++]='0'+value/10000%10;out[i++]='.';
    for(int a=1000;a;a/=10)out[i++]='0'+value/a%10;
    out[i]=0;
}
static void locationUI(void){
    header("所在地","左右调整");
    char x[10],y[10];locCoord(x,lx);locCoord(y,ly);
    const char *titles[]={"省份","城市","区县","精确坐标","纬度 N","经度 E","调节步长"};
    const char *steps[]={"0.0001","0.001","0.01","0.1","1","10"};
    const char *values[]={fromPC?"电脑配置":lp[li[0]].name,fromPC?"自定义":lc[lcity()].name,fromPC?place:(const char*)ldist+4,lexact?"开启":"区域参考点",y,x,steps[lg]};
    for(int j=0;j<7;j++){
        int cy=94+j*49;
        if(j==lr)hachi_rect(28,cy-20,4,40,red);
        txt(46,cy,21,j==lr?red:fg,titles[j]);
        int size=len(values[j])>48?15:20;
        txt(206,cy,size,j==lr?red:sub,values[j]);
    }
    buttons("保存","取消");
}
