#include "hachi.h"
#include "hachi_input.h"
#define NA -9999
typedef struct {int temp,code,pop,rain,lo,hi,sunrise,sunset;} Day; // rain tenths mm, sun local minute
typedef struct {int temp,code,feel,wind,dir,hum,pressure,vis,uv,aqi,pm25,pm10,stamp,hour0,day0;Day d[7],h[24];} Weather; // wind km/h vis m, stamp/hour0/day0 local epoch MINUTES
static Weather w;
static int now,lat,lon,page,sel,theme,motion,elapsed,age,offline; // local epoch minutes UTC+8, coords 1e-4 deg, elapsed total ms, age page ms
static char place[64];
enum {HOME,WEEK,HOUR,DETAIL,ASTRO,SETTINGS};
// Touch control ids. One bar id covers the bottom strip; the tap x picks the item.
enum {HIT_PAGE=1,HIT_BAR=10,HIT_HOUR=20,HIT_ROW=30};
static hachi_input_t pointer;
static int hourBase;
static int fahrenheit;
static int fg,bg,red,sub,line;
static void txt(int x,int y,int size,int color,const char*s); // left, vertically CENTERED
static void num(int x,int y,int size,int color,int value,const char*suffix); // left, NA shows --
static void dot(int x,int y,int radius,int color);
static void rule(int y);
static void header(const char*title,const char*right);

static void hm(int x,int y,int size,int color,int minutes);
static int len(const char*s);
