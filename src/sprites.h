#include "generated/art.h"
static void paint(int i,int j,int c){
 unsigned char*p=art[i].b+1+2*j;int z=((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31);p[0]=z;p[1]=z>>8;
}
static void drawArt(int i,int x,int y){
 Art*a=&art[i];paint(i,a->b[0]-1,bg);hachi_sprite(x-a->w/2,y-a->h/2,a->w,a->h,a->b,a->n);
}
static void pic(int i,int x,int y,int c,int d){
 paint(i,0,c);if(art[i].b[0]>2)paint(i,1,d);drawArt(i,x,y);
}

static void moonDisk(int phase,int x,int y,int bright){
 for(unsigned i=0;i<sizeof(moonMasks);++i)paint(Imoon,i,(moonMasks[i]&(1<<phase))?bright:line);
 drawArt(Imoon,x,y);
}
