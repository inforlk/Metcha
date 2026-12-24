"""Crea patches/Quaterna Basic.vcv: Quaterna modulando un VCO, un filtro y un VCA de Fundamental."""
import json,subprocess,tempfile
from pathlib import Path
R=Path(__file__).resolve().parents[2]
def P(d): return [{'id':k,'value':v} for k,v in sorted(d.items())]
q={**{i:v for i,v in enumerate([.125,.3125,.1875,.6875])},14:.25,16:1,17:1,18:.15,19:1,**{24+i:1 for i in range(4)}}
F=lambda i,m,x,p={}:dict(id=i,plugin='Fundamental',model=m,version='2.6.4',params=P(p),pos=[x,0])
mods=[dict(id=1,plugin='Metcha',model='Quaterna',version=json.loads((R/'plugin.json').read_text())['version'],params=P(q),pos=[0,0]),
 F(2,'VCO',32,{2:-24}),F(3,'VCF',41,{0:.42,2:.35,3:.32,5:.25}),F(4,'VCA',48,{0:.6}),F(5,'Scope',53,{0:1,2:1}),
 dict(id=6,plugin='Core',model='AudioInterface2',version='2.6.6',params=P({0:.7}),pos=[66,0],data=dict(audio=dict(inputOffset=0,outputOffset=0),dcFilter=True))]
col=['#f3374b','#ffb437','#00b56e','#3695ef']
cables=[(1,2,2,0),(2,2,3,3),(1,1,3,0),(1,0,3,1),(3,0,4,2),(1,3,4,1),(4,0,6,0),(4,0,6,1),(4,0,5,0),(1,1,5,1)]
patch=dict(version='2.6.6',zoom=1.0,modules=mods,masterModuleId=6,cables=[dict(id=100+i,outputModuleId=a,outputId=b,inputModuleId=c,inputId=d,color=col[i%4]) for i,(a,b,c,d) in enumerate(cables)])
with tempfile.TemporaryDirectory() as t:
    (Path(t)/'patch.json').write_text(json.dumps(patch,indent=1))
    tar=subprocess.run(['tar','cf','-','-C',t,'patch.json'],check=True,capture_output=True).stdout
    subprocess.run(['zstd','-q','-f','-o',str(R/'patches/Quaterna Basic.vcv')],input=tar,check=True)
