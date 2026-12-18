import json,pathlib
D=json.loads(pathlib.Path('美术素材/Mixamo/动作预览.html').read_text(encoding='utf8').split('const data=')[1].split(', el=')[0])

with open('Source/Demo_005/SickleMotion.inl','w') as file:
 print('// Mixamo component-space unit directions. Arms, trunk and shoulder line.',file=file)
 print('static const FVector SickleMotion[3][25][6]={',file=file)
 for i,clip in enumerate(['Stable Sword Inward Slash','Stable Sword Outward Slash','Sword And Shield Slash']):
  a=D[clip];side=['Left','Right','Right'][i];other='Left' if i else 'Right'
  print('{',file=file)
  for j in range(25):
   start,peak,end=[(23,35,49),(14,25,40),(26,39,56)][i]
   f=start+(peak-start)*j/10 if j<=10 else peak+(end-peak)*(j-10)/14
   def pos(n):
    k=a['names'].index(n)
    return [x+(y-x)*(f-int(f)) for x,y in zip(a['frames'][int(f)][k],a['frames'][int(f)+1][k])]
   def unit(x,y):
    dx,dy,dz=[b-a for a,b in zip(pos(x),pos(y))]
    l=(dx*dx+dy*dy+dz*dz)**.5
    return 'FVector(%.5f,%.5f,%.5f)'%(dx*(1 if i else -1)/l,-dy/l,dz/l)
   row=[unit(h+x,h+y) for h in [side,other] for x,y in [('Arm','ForeArm'),('ForeArm','Hand')]]
   row.extend([unit('Hips','Neck'),unit(other+'Arm',side+'Arm')])
   print('{'+','.join(row)+'},',file=file)
  print('},',file=file)
 print('};',file=file)
