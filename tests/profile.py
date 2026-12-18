"""Instrument the exact C parsing and rendering paths with captured public responses for WAMR budget tests."""
from pathlib import Path
from subprocess import run
import json,tempfile
root=Path.cwd()
pet=Path.home()/'.claw-pet/authoring/petui'
with tempfile.TemporaryDirectory() as t:
 p=Path(t); app=(root/'app.c').read_text()
 files=[(root/'tests'/f'{f}.json').read_text() for f in ['current','hours','air']]
 code='static int probe;\n'
 for j,s in enumerate(files):
  code+='static const char sample%d[]=%s;\n'%(j,json.dumps(s))
 code+='if(lat&&lat!=123456){switch(probe++){'
 for j in range(3):
  code+='case %d:__builtin_memcpy(body,sample%d,sizeof(sample%d));if(!parseFeed(%d))__builtin_trap();cacheFeed(%d,1);break;'%(j,j,j,j,j)
 code+='default:break;}}else network();'
 app=app.replace('network();',code).replace('#include "',f'#include "{root}/')
 (p/'probe.c').write_text(app)
 trace='clock 1797605100000 480\nframe 0\ninput button.sw1.short_press\ninput button.sw1.short_press\nframe 300\nframe 300\nframe 300\ntext 多云\n'+ '\n'.join((root/'game.trace').read_text().splitlines()[5:])+'\n'
 (p/'game.trace').write_text(trace)
 run([pet,'build',p/'probe.c',root/'package',p/'probe.hachiapp'],check=True)
 run([pet,'profile-wasm',p/'probe.hachiapp','--trace',p/'game.trace'],check=True)
