#include "hachi.h"
#define NA -9999
typedef struct {int temp,code,pop,rain,lo,hi,sunrise,sunset;} Day; // rain tenths mm, sun local minute
typedef struct {int temp,code,feel,wind,dir,hum,pressure,vis,uv,aqi,pm25,pm10,stamp,hour0,day0;Day d[7],h[24];} Weather; // wind km/h vis m, stamp/hour0/day0 local epoch MINUTES
static Weather w;
static int now,lat,lon,page,sel,theme,motion,elapsed,age,offline; // local epoch minutes UTC+8, coords 1e-4 deg, elapsed total ms, age page ms
static char place[64];
enum {HOME,WEEK,HOUR,RAIN,DETAIL,ALERT,ASTRO,SETTINGS,LOCATION};
static int fg,bg,red,sub,line;
static void txt(int x,int y,int size,int color,const char*s); // left, vertically CENTERED
static void num(int x,int y,int size,int color,int value,const char*suffix); // left, NA shows --
static void dot(int x,int y,int radius,int color);
static void rule(int y);
static void header(const char*title,const char*right);
static void footer(const char*l,const char*r);
static void hm(int x,int y,int size,int color,int minutes);
static int len(const char*s);
