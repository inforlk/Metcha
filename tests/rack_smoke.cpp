#include "../src/MetchaGemina.cpp"
Plugin* pluginInstance = nullptr;
int main(){
 MetchaGemina m;
 m.stepMode=MetchaGemina::ST_FWRV;
 for(int k: {0, 63}) {
  m.stepBegin=m.stepEnd=m.slot=k;
  for(int i=0;i<10;i++){m.stepPreset(0);assert(m.slot==k);}
 }
 m.presets[0].s.echo=45;
 using E = MetchaGemina::Edit;
 assert(m.enqueue({E::MacroRoute,0}));
 assert(m.enqueue({E::Factory}));
 rack::engine::Module::ProcessArgs args={}; args.sampleRate=48000; args.sampleTime=1.f/48000;
 m.process(args);
 assert(m.set.comboB && m.presets[0].s.echo==45);
 m.process(args);
 MetchaGemina::Display view;
 m.readDisplay(view);
 assert(view.set.comboB && m.presets[0].s.echo==0);
 m.quality.store(2); auto saved=m.dataToJson(); m.quality.store(0); m.dataFromJson(saved); assert(m.quality.load()==2);
 json_object_del(saved,"quality"); m.dataFromJson(saved); assert(m.quality.load()==0); json_decref(saved);
 char a[9],b[9];view.lcd(a,b);printf("Rack SDK smoke PASS %s %s\n",a,b);
}
