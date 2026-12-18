#include "../src/MetchaGemina.cpp"
#include <cassert>
#include <set>
#include <fstream>
Plugin* pluginInstance=nullptr;
int main() {
 using M=MetchaGemina;
 M m;
 int counts[8]={};
 int factoryCount=0,userCount=0,newCount=0,silent=0;
 std::set<std::string> names;
 float minPeak=9999,maxPeak=0;
 std::ofstream out("build/factory-catalog.csv");
 out<<"Slot,Name,Category,Requires SYNC trigger\n";
 for(int i=0;i<PRESET_SLOTS;i++){
  const auto& p=m.factory[i];
  assert(p.category>=0&&p.category<8);
  assert(strlen(p.name)<=8);
  if(!isFactorySlot(i)){userCount++;continue;}
  factoryCount++;counts[p.category]++;assert(names.insert(p.name).second);
  out<<i+1<<","<<p.name<<","<<CATEGORIES[p.category]<<","<<(p.s.perc?"Yes":"No")<<"\n";
  if(i<LEGACY_PRESETS)continue;
  newCount++;
  for(int n=0;n<NKNOB;n++)assert(std::isfinite(p.knob[n])&&p.knob[n]>=(n==0?-4.f:n==1||n==7?-1.f:0.f)&&p.knob[n]<=(n==0?4.f:1.f));
  assert(p.s.bank[0]>=0&&p.s.bank[0]<NB&&p.s.bank[1]>=0&&p.s.bank[1]<NB&&p.s.combo>=0&&p.s.combo<16&&p.s.chordType>=0&&p.s.chordType<96);
  gemina::Engine e;e.setSampleRate(48000.f);e.setQuality(ECO);
  Controls c;c.coarse=p.knob[0];c.fine=p.knob[1];c.intfm=p.knob[2];c.ratio=p.knob[3];c.shape1=p.knob[4];c.shape2=p.knob[5];c.fold=p.knob[6];c.modB=p.knob[7];
  float peak=0;double sum=0;
  for(int j=0;j<4096;j++){
   c.syncHigh=j>=8&&j<24;
   Out a=e.process(c,p.s);assert(std::isfinite(a.out1)&&std::isfinite(a.out2)&&std::isfinite(a.fold)&&std::isfinite(a.pulse));
   peak=std::max(peak,std::abs(a.out1));sum+=a.out1*a.out1;
  }
  if(peak<.01f||sum<.0001){printf("SILENT: %s peak=%g rms=%g\n",p.name,peak,sqrt(sum/4096));silent++;}
  minPeak=std::min(minPeak,peak);maxPeak=std::max(maxPeak,peak);
 }
 assert(factoryCount==256&&userCount==128&&newCount==192&&silent==0);
 for(int i=1;i<=7;i++){assert(counts[i]>=27);printf("%s: %d factory presets\n",CATEGORIES[i],counts[i]);}
 printf("Init/Unsorted: %d, total=%d; new=%d, user slots=%d; new MAIN peak range %.3f to %.3f V\n",counts[0],factoryCount,newCount,userCount,minPeak,maxPeak);
 // All encoder, LCD, patch and bank positions include the expanded end.
 m.slot=PRESET_SLOTS-1;m.focus=M::P_SLOT;m.turn(1);assert(m.slot==0);m.turn(-1);assert(m.slot==PRESET_SLOTS-1);
 m.focus=M::P_STEPEND;m.stepEnd=PRESET_SLOTS-2;m.turn(10);assert(m.stepEnd==PRESET_SLOTS-1);
 m.loadPreset(319);assert(m.slot==319&&m.set.bank[0]==m.factory[319].s.bank[0]);
 m.slot=383;m.presets[383].category=3;m.presets[383].favorite=true;std::strcpy(m.presets[383].name,"MyLast");
 m.presets[80].favorite=true;std::strcpy(m.presets[80].name,"OldUser");m.presets[80].knob[0]=-1.5;
 auto root=m.dataToJson();M restored;restored.dataFromJson(root);
 assert(restored.slot==383&&restored.stepEnd==383&&restored.presets[383].favorite&&std::string(restored.presets[383].name)=="MyLast");
 auto a=json_object_get(root,"presets");
 while(json_array_size(a)>LEGACY_PRESETS)json_array_remove(a,json_array_size(a)-1);
 json_object_set_new(root,"slot",json_integer(80));
 M legacy;legacy.dataFromJson(root);
 assert(legacy.slot==80&&legacy.presets[80].favorite&&std::string(legacy.presets[80].name)=="OldUser"&&legacy.presets[80].knob[0]==-1.5f);
 assert(legacy.presets[128].category==1&&legacy.presets[319].category==7);
 assert(std::string(legacy.presets[383].name)=="User384");
 // Legacy bank import is position-preserving and leaves added slots intact.
 legacy.loadBank(root);assert(legacy.presets[128].category==1&&legacy.presets[80].favorite);
 json_decref(root);
 // Exercise the same LED widget used in all nine locations against Rack SDK.
 for(int i=0;i<M::LIGHTS_LEN;i++){
  ThemeLed led;led.module=&m;led.firstLightId=i;m.lights[i].setBrightness(1.f);
  for(int t=0;t<THEME_COUNT;t++){m.panelTheme=t;led.step();auto color=themeLedColor(t);
   assert(led.getNumColors()==1&&fabs(led.baseColors[0].r-color.r)<1e-5f&&fabs(led.baseColors[0].g-color.g)<1e-5f&&fabs(led.baseColors[0].b-color.b)<1e-5f);}
 }
 puts("PASS factory: 192 independent audio renders, 256 unique factory names, 384 slots, legacy bank and patch migration, 9 LED widgets x 3 themes");
}
