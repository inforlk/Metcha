"""Comprueba el patch de ejemplo contra los identificadores del código."""
import json,re,subprocess
from pathlib import Path
R=Path(__file__).resolve().parents[2]
raw=subprocess.run(['zstd','-dc',str(R/'patches/Quaterna Basic.vcv')],check=True,capture_output=True).stdout
patch=json.loads(subprocess.run(['tar','xOf','-','patch.json'],input=raw,check=True,capture_output=True).stdout)
plugin=json.loads((R/'plugin.json').read_text())
source=(R/'src/quaterna/Quaterna.cpp').read_text()
def count(enum):
    body=re.sub(r'//.*','',re.search(r'enum '+enum+r' \{(.*?)\};',source,re.S)[1])
    return sum(4 if m[1] else 1 for m in re.finditer(r'ENUMS\((\w+), 4\)|(\w+)',body))-1
modules={m['id']:m for m in patch['modules']}
own=[m for m in patch['modules'] if m['plugin']==plugin['slug']]
assert len(own)==1 and own[0]['model']=='Quaterna' and own[0]['version']==plugin['version']
assert all(0<=p['id']<count('ParamId') for p in own[0]['params'])
for c in patch['cables']:
    assert c['outputModuleId'] in modules and c['inputModuleId'] in modules
    if c['outputModuleId']==own[0]['id']:assert 0<=c['outputId']<4
assert {c['outputId'] for c in patch['cables'] if c['outputModuleId']==own[0]['id']}=={0,1,2,3}
print('Patch de ejemplo: OK')
