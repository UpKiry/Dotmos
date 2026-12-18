// Dot-matrix readouts: Doto glyphs baked as two-colour palette sprites by
// tools/font_subset.py. The host decodes the runs; the runtime only patches
// the palette with the active theme colours.
#include "generated/pixelfont.h"
static unsigned short pix565(int c){return ((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31);}
static const PixGlyph* dglyph(int px,int cp){
 const PixGlyph*t=px==24?pixG24:px==32?pixG32:px==36?pixG36:pixG48;
 int n=px==24?18:18;
 for(int i=0;i<n;i++)if(t[i].cp==cp)return &t[i];
 return 0;
}
// Draw a numeric string with the Doto bucket chosen from the legacy size.
static int dnum(int x,int y,int size,int c,const char*s){
 int px=size>=40?48:size>=28?36:size>=22?32:24;
 unsigned short fg=pix565(c),paper=pix565(bg);
 int start=x;
 while(*s){
  const PixGlyph*g=dglyph(px,*s++);if(!g)continue;
  unsigned char*p=pixData+g->off;
  p[1]=paper;p[2]=paper>>8;p[3]=fg;p[4]=fg>>8;
  hachi_sprite(x,y-g->h/2,g->w,g->h,p,g->bytes);
  x+=g->w;
 }
 return x-start;
}
