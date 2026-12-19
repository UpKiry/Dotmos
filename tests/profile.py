"""Instrument the exact C parsing and rendering paths with captured public responses for WAMR budget tests."""
from pathlib import Path
from subprocess import run
import json,tempfile,os
root=Path(__file__).resolve().parents[1]
pet=os.environ.get('PETUI') or Path.home()/'.claw-pet/authoring/petui'
with tempfile.TemporaryDirectory() as t:
 p=Path(t); app=(root/'app.c').read_text()
 files=[(root/'tests/fixtures'/f'{f}.json').read_text() for f in ['current','hours','air']]
 code='static volatile int probe;\n'
 for j,s in enumerate(files):
  code+='static const char sample%d[]=%s;\n'%(j,json.dumps(s))
 code+='if(!lat){lat=348000;lon=1136700;add(place,"郑州");}\nif(probe<0)network();\nif(lat&&lat!=123456){switch(probe++){'
 for j in range(3):
  code+='case %d:__builtin_memcpy(body,sample%d,sizeof(sample%d));if(!parseFeed(%d))__builtin_trap();cacheFeed(%d,1);break;'%(j,j,j,j,j)
 code+='default:break;}}else network();'
 assert app.count('network();')==1, 'update probe injection point'
 app=app.replace('network();',code).replace('#include "',f'#include "{root}/')
 (p/'probe.c').write_text(app)
 trace='clock 1797605100000 480\nframe 0\nframe 300\nframe 300\nframe 300\ntext 多云\n'
 trace+='''
input knob.rotate_ccw
frame 200
text 七日预报
text SW1
text 主页
input knob.rotate_cw
frame 200
text 多云
input knob.rotate_cw
frame 200
text 逐小时预报
text 前一小时
text 后一小时
input knob.rotate_cw
frame 200
input button.sw1.short_press
frame 100
input joystick.up
frame 100
text 日月时刻
input button.sw1.short_press
frame 100
input joystick.down
frame 100
text 气象详情
text 空气质量
input button.sw1.short_press
frame 100
input button.sw2.short_press
frame 100
text 设置
text SW2
text 确认
input joystick.down
input joystick.down
input joystick.down
input joystick.down
frame 100
input button.sw1.short_press
frame 100
text 电脑端组件详情填写地区与经纬度。
input button.sw2.short_press
frame 100
input button.sw2.short_press
frame 100
observe
event 1 80 447
frame 0
event 3 80 447
frame 0
appeared 七日预报
'''
 (p/'game.trace').write_text(trace)
 run([pet,'build',p/'probe.c',root/'package',p/'probe.hachiapp'],check=True)
 run([pet,'profile-wasm',p/'probe.hachiapp','--trace',p/'game.trace'],check=True)
