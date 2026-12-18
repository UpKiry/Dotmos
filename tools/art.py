"""Pack original dot shapes as native PetUI two-byte RGB565 palette runs."""
import math,itertools,sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
out=Path(sys.argv[1]) if len(sys.argv)>1 else root/'src/generated/art.h'
f=out.open('w',encoding='utf-8')
print('typedef struct{int w,h,n;unsigned char*b;} Art;',file=f)
ids=[]
def art(name,w,h,dots):
 a=[0]*(w*h)
 for x,y,r,c in dots:
  for i in range(max(0,x-r),min(w,x+r+1)):
   for j in range(max(0,y-r),min(h,y+r+1)):
    if (i-x)**2+(j-y)**2<=r*r:a[j*w+i]=c+1
 # Explicit background occupies the final palette entry. No transparent skips.
 n=max(a)
 a=[p or n+1 for p in a]
 b=[n]+[0,0]*n
 for row in range(h):
  for k,g in itertools.groupby(a[row*w:(row+1)*w]):
   m=sum(1 for _ in g)
   while m:
    z=min(m,128);b.extend([127+z,k]);m-=z
 print('static unsigned char pic_%s[]={%s};'%(name,','.join(map(str,b))),file=f)
 ids.append((name,w,h,len(b)))
# Direction icons are native pixels, independent of firmware Unicode coverage.
for k in range(4):
 pts=[]
 for i in range(-9,10):
  for j in range(-9,10):
   if abs(j)<=1 or (-8<=i<=0 and abs(i+8-abs(j))<=1):
    x,y=[(i,j),(-i,j),(j,i),(j,-i)][k]
    pts.append((10+x,10+y,0,1))
 art("arrow%d"%k,21,21,pts)
for name,n,step,r in [('digit',7,14,6),('minus',4,12,5),('strip',21,10,3)]:
 art(name,n*step,2*r+1,[(step//2+step*i,r,r,i+1)for i in range(n)])
# Small units are pixel glyphs so no device font coverage is assumed.
for j in [3,5]:
 art('degree%d'%j,2*j+1,2*j+1,[(x+j,y+j,0,1) for x in range(-j,j+1) for y in range(-j,j+1) if (j-2)**2<(x*x+y*y)<=j*j+1])
glyphs=[
 (0,5,["#...#","#...#","#...#","#...#","#####","#....","#...."]),
 (13,5,[".####","#...#","#...#","#...#",".####","....#",".###."]),
 (26,1,["...#","...#","..#.","..#.",".#..",".#..","#..."]),
 (37,5,["##.###","#.#..#","#.#..#","#.#..#","#.#..#"]),
 (51,0,["###","..#",".##","..#","###"])]
art("pmUnit",57,19,[(x+i*2+a,y+j*2+b,0,1)for x,y,g in glyphs for j,row in enumerate(g) for i,ch in enumerate(row) if ch=="#" for a in range(2)for b in range(2)])
art("gauge",120,7,[(4+8*k,3,3,k+1) for k in range(15)])
for j in range(1,8):art('dot%d'%j,2*j+1,2*j+1,[(j,j,j,1)])
for j in range(19):
 art('bar%d'%j,9,7*max(1,j),[(4,7*max(1,j)-4-i*7,3,1)for i in range(max(j,1))])
for k in range(1,7):
 a=[]
 for x in range(-8,9):
  for y in range(-7,8):
   q=x*x+y*y
   if k==1:
    if q<=17 or (36<=q<=53 and (x*y==0 or abs(x)==abs(y))):a.append((25+x*3,23+y*3,1,2))
   elif (x+5)**2+y*y<=9 or (x-1)**2+(y+2)**2<=19 or (x-5)**2+y*y<=9 or (0<=y<=3 and abs(x)<=5):a.append((25+x*3,23+y*3,1,1))
   elif k>2 and y in (5,6,7) and abs(x)<=6 and (x+y)%4==2:a.append((25+x*3,23+y*3,1,2 if k>=5 else 1))
 art('mini%d'%k,51,46,a)
art('cloud',179,110,[(89+x*10,68+y*10,4 if y<2 else 3,1)for x in range(-8,9)for y in range(-6,4)if (x+5)**2+y*y<=9 or (x-1)**2+(y+2)**2<=19 or (x-5)**2+y*y<=9 or (0<=y<=3 and abs(x)<=5)])
for j in range(2):
 art('sun%d'%j,170,170,[(85+x*6,85+y*6,3 if x+y<1 else 2 if x+y<11 else 1,1)for x in range(-13,14)for y in range(-13,14)if x*x+y*y<=175 and (not j or y<2)])
# Symmetric 20x20 dot grid. Each point is lit for a contiguous 180-degree
# interval around full moon, so one starting degree represents a whole class.
moon=[]
for yi in range(-19,20,2):
 y=yi/2
 for xi in range(-19,20,2):
  x=xi/2
  if x*x+y*y>101:continue
  R=math.sqrt(101-y*y)
  lit=[]
  for j in range(360):
   if j==0:on=False
   elif j<180:on=x/R>math.cos(math.radians(j))+1e-12
   elif j==180:on=True
   else:on=x/R<-math.cos(math.radians(j))-1e-12
   if on:lit.append(j)
  assert len(lit)==180 and lit==list(range(lit[0],lit[0]+180)),(x,y,lit[:3])
  moon.append((x,y,lit[0]))
assert len(moon)==316
starts=sorted(set(s for _,_,s in moon))
assert len(starts)==100 and starts[-1]<=255
a=[(64+int(x*6),64+int(y*6),2,1+starts.index(s)) for x,y,s in moon]
counts=[sum(1 for _,_,s in moon if s<=d<s+180) for d in range(360)]
illum=[(n*100+len(moon)//2)//len(moon) for n in counts]
assert illum[0]==0 and illum[90]==50 and illum[180]==100 and illum[270]==50
assert all(illum[d]==illum[360-d] for d in range(1,360))
for d,n in enumerate(counts):
 assert abs(n*100/len(moon)-(1-math.cos(math.radians(d)))*50)<=2,(d,n)
print("static const unsigned char moonStarts[]={"+",".join(map(str,starts))+"};",file=f)
print("static const unsigned char moonIllum[]={"+",".join(map(str,illum))+"};",file=f)
art('moon',129,129,a)
art('arc',242,120,[(round(121-115*math.cos(k*math.pi/36)),round(113-108*math.sin(k*math.pi/36)),2,1)for k in range(37)]+[(9+7*k,113,1,2)for k in range(32)])
art('ring',44,44,[(round(22+19*math.sin(k*math.pi/12)),round(22-19*math.cos(k*math.pi/12)),1,1)for k in range(24)])
print('enum {'+','.join('I'+a[0] for a in ids)+'};static Art art[]={',file=f)
for n,w,h,l in ids:print('{%d,%d,%d,pic_%s},'%(w,h,l,n),file=f)
print('};',file=f)
print(sum(a[3]for a in ids))

# Match labels to the packaged keys, and reject incompatible directional remaps.
import json
actions={b['action']:b['event'] for b in json.load(open(root/'package/buttons.json',encoding='utf-8'))}
for action,event in zip(('left','right','up','down'),('knob.rotate_ccw','knob.rotate_cw','joystick.up','joystick.down')):
 assert actions['lab.'+action]==event
for k in ('a','b'):
 event=actions['lab.'+k]
 assert event in ('button.sw1.short_press','button.sw2.short_press')
 print('#define DOT_KEY_'+k.upper()+' "'+event.split('.')[1].upper()+'"',file=f)

f.close()
