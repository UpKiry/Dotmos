#include "generated/art.h"
static void paint(int i,int j,int c){
 unsigned char*p=art[i].b+1+2*j;int z=((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31);p[0]=z;p[1]=z>>8;
}
static void drawArtBg(int i,int x,int y,int back){
 Art*a=&art[i];paint(i,a->b[0]-1,back);hachi_sprite(x-a->w/2,y-a->h/2,a->w,a->h,a->b,a->n);
}
static void drawArt(int i,int x,int y){drawArtBg(i,x,y,bg);}
static void pic(int i,int x,int y,int c,int d){
 paint(i,0,c);if(art[i].b[0]>2)paint(i,1,d);drawArt(i,x,y);
}
static void picBg(int i,int x,int y,int c,int d,int back){
 paint(i,0,c);if(art[i].b[0]>2)paint(i,1,d);drawArtBg(i,x,y,back);
}

static int moonDeg(int angle){
 int d=((angle+50)/100)%360;return d<0?d+360:d;
}
static void moonDisk(int angle,int x,int y,int bright){
 int deg=moonDeg(angle);
 for(unsigned i=0;i<sizeof(moonStarts);++i){
  int off=deg-moonStarts[i];if(off<0)off+=360;
  paint(Imoon,i,off<180?bright:line);
 }
 drawArt(Imoon,x,y);
}
