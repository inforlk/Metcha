#include "../src/MetchaGemina.cpp"
Plugin* pluginInstance=nullptr;
int main(){
 using M=MetchaGemina;M m;
 assert(m.presets.size()==PRESET_SLOTS);
 for(int b=0;b<128;b++)for(int w=0;w<8;w++){
 auto a=tables().get(b,w,0);float peak=0;for(int i=0;i<512;i++){assert(std::isfinite(a[i]));peak=std::max(peak,std::abs(a[i]));}assert(peak>.1f);}
 for(int i=0;i<96;i++)assert(CHORD_BASE[i].n>=1&&CHORD_BASE[i].n<=6);
 M::ProcessArgs args={};args.sampleRate=48000;args.sampleTime=1.f/48000;
 auto& pitch=m.inputs[M::VOCT1_INPUT];pitch.channels=16;for(int i=0;i<16;i++)pitch.setVoltage(i/12.f,i);
 for(auto& o:m.outputs)o.channels=1;
 for(int k=0;k<64;k++){
 m.apply(m.presets[k]);m.set.combo=k%16;
 for(int j=0;j<320;j++){m.process(args);for(auto& o:m.outputs){assert(o.getChannels()==16);for(int i=0;i<16;i++)assert(std::isfinite(o.getVoltage(i)));}}
 }
 assert(m.outputs[M::MAIN_OUTPUT].getVoltage(0)!=m.outputs[M::MAIN_OUTPUT].getVoltage(15));
 m.slot=127;m.presets[127].favorite=true;m.set.chordType=95;m.set.bank[0]=128;
 std::vector<float> x(4096);for(int i=0;i<4096;i++)x[i]=sin(2*M_PI*i/512);
 auto bytes=wave230::encode(x.data());auto y=wave230::decode(bytes,512);
 assert(std::abs(y[128]-1)<.001);m.installWave(y);
 auto root=m.dataToJson();M restored;restored.dataFromJson(root);json_decref(root);
 assert(restored.wave&&restored.slot==127&&restored.presets[127].favorite&&restored.set.chordType==95&&restored.set.bank[0]==128);
 restored.process(args);bool rejected=false;try{wave230::decode({1,2,3},512);}catch(...){rejected=true;}assert(rejected);
 printf("PASS 1024 waves, 96 chord entries, 256 factory slots, 16 JOIN, 16-channel outputs, WAV and patch roundtrip, truncated WAV rejection\n");
}
