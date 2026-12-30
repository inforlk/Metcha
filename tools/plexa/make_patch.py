"""Crea patches/Plexa Basic.vcv: un VCO de Fundamental a través de Plexa, con osciloscopio y salida de audio."""
import json,subprocess,tempfile
from pathlib import Path
R=Path(__file__).resolve().parents[2]
P=lambda d:[{'id':k,'value':v} for k,v in sorted(d.items())]
F=lambda i,m,x,p={}:dict(id=i,plugin='Fundamental',model=m,version='2.6.4',params=P(p),pos=[x,0])
mods=[F(1,'VCO',0,{2:-24}),dict(id=2,plugin='Metcha',model='Plexa',version=json.loads((R/'plugin.json').read_text())['version'],params=[],pos=[9,0]),F(3,'Scope',37,{0:1,2:1}),
 dict(id=4,plugin='Core',model='AudioInterface2',version='2.6.6',params=P({0:.7}),pos=[50,0],data=dict(audio=dict(inputOffset=0,outputOffset=0),dcFilter=True))]
# VCO (sierra) -> IN L; OUT L y R -> audio; OUT L -> osciloscopio
cables=[(1,2,2,0),(2,2,4,0),(2,3,4,1),(2,2,3,0)]
col=['#f3374b','#ffb437','#00b56e','#3695ef']
patch=dict(version='2.6.6',zoom=1.0,modules=mods,masterModuleId=4,cables=[dict(id=100+i,outputModuleId=a,outputId=b,inputModuleId=c,inputId=d,color=col[i%4]) for i,(a,b,c,d) in enumerate(cables)])
with tempfile.TemporaryDirectory() as t:
    (Path(t)/'patch.json').write_text(json.dumps(patch,indent=1))
    tar=subprocess.run(['tar','cf','-','-C',t,'patch.json'],check=True,capture_output=True).stdout
    subprocess.run(['zstd','-q','-f','-o',str(R/'patches/Plexa Basic.vcv')],input=tar,check=True)
