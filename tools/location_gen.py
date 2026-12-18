"""python3 tools/location_gen.py coords.txt LICENSE
Inputs from https://github.com/pyecharts/geo-region-coords (master, MIT).
Coordinates are approximate regional points, not GPS positions.
"""
from pathlib import Path
import json,sys
stack=[]
provs={}
for line in open(sys.argv[1],encoding='utf8',errors='ignore'):
    if not line.endswith(',\n') and not line.rstrip().endswith(']'): continue
    name,(x,y)=next(iter(json.loads('{'+line.rstrip().rstrip(',')+'}').items()))
    if name.isascii():continue
    while stack and (not name.startswith(stack[-1]) or name==stack[-1]):stack.pop()
    part=name[len(stack[-1]) if stack else 0:]
    if not stack: prov=part;provs[prov]={}
    elif len(stack)==1:
        city=part;provs[prov][city]={}
        if prov in ('北京','天津','上海','重庆','香港','澳门'):provs[prov][city][city]=(x,y)
    elif len(stack)==2 and prov not in ('北京','天津','上海','重庆','香港','澳门'):provs[prov][city][part]=(x,y)
    stack.append(name)
print([(p,len(c),sum(len(r) for r in c.values())) for p,c in provs.items()][:43])
print(len(provs))
data=bytearray()
def add(name): data.extend(name.encode()+b'\0')
def encode(s):
    return ''.join('\\%03o'%b for b in s)
P=[]; C=[]
for prov,cities in provs.items():
    if prov in ('北京','天津','上海','重庆','香港','澳门'):
        cities={prov:{c:v[c] for c,v in cities.items()}}
    if not any(cities.values()):continue
    P.append((prov,len(C)))
    for city,areas in cities.items():
        valid=[(n,x,y) for n,(x,y) in areas.items() if 73<x<136 and 3<y<54]
        if not valid:continue
        C.append((city,len(data),len(valid)))
        for n,x,y in valid:
            data.extend(round(y*1000).to_bytes(2,'little'))
            data.extend(round((x-73)*1000).to_bytes(2,'little'))
            add(n)
assert 30<=len(P)<=34 and len(data)<65535
print('size',len(data),'districts',sum(c[2] for c in C))
with (Path(__file__).resolve().parents[1]/'src/generated/location_data.h').open('w',encoding='utf8') as f:
    print('/* Source https://github.com/pyecharts/geo-region-coords\n'+Path(sys.argv[2]).read_text()+'*/',file=f)
    print("static const char locationLicense[] __attribute__((used))="+json.dumps(Path(sys.argv[2]).read_text())+";",file=f)
    print('static const struct {const char *name; unsigned short start;} lp[]={',file=f)
    for p,b in P+[('',len(C))]:print('{"%s",%s},'%(p,b),file=f)
    print('};\nstatic const struct {const char *name;unsigned short start,count;} lc[]={',file=f)
    for c,b,n in C:print('{"%s",%s,%s},'%(c,b,n),file=f)
    print('};\nstatic const unsigned char ld[]=',file=f)
    for i in range(0,len(data),256): print('"'+encode(data[i:i+256])+'"',file=f)
    print(';',file=f)
