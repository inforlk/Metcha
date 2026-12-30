"""Comprueba el patch de ejemplo contra los identificadores del código."""
import json,re,subprocess
from pathlib import Path
R=Path(__file__).resolve().parents[2]
raw=subprocess.run(['zstd','-dc',str(R/'patches/Plexa Basic.vcv')],check=True,capture_output=True).stdout
patch=json.loads(subprocess.run(['tar','xOf','-','patch.json'],input=raw,check=True,capture_output=True).stdout)
plugin=json.loads((R/'plugin.json').read_text())
source=(R/'src/plexa/Module.hpp').read_text()
def count(enum):
    body=re.sub(r'//.*','',re.search(r'enum '+enum+r' \{(.*?)\};',source,re.S)[1])
    return sum(int(m[1] or 1) for m in re.finditer(r'ENUMS\(\w+, (\d+)\)|\w+',body))-1
modules={m['id']:m for m in patch['modules']}
own=[m for m in patch['modules'] if m['plugin']==plugin['slug']]
assert len(own)==1 and own[0]['model']=='Plexa' and own[0]['version']==plugin['version']
assert all(0<=p['id']<count('ParamId') for p in own[0]['params'])
for c in patch['cables']:
    assert c['outputModuleId'] in modules and c['inputModuleId'] in modules
    if c['outputModuleId']==own[0]['id']:assert 0<=c['outputId']<count('OutputId')
    if c['inputModuleId']==own[0]['id']:assert 0<=c['inputId']<count('InputId')
assert {c['outputId'] for c in patch['cables'] if c['outputModuleId']==own[0]['id']}=={2,3}
assert (count('ParamId'),count('InputId'),count('OutputId'))==(91,20,4)
print('Patch de ejemplo: OK')
