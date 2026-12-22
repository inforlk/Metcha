 NVGcolor accent() const {return themeLcdColor(module?module->panelTheme.load():0);}
 NVGcolor secondary() const {return nvgLerpRGBA(accent(),nvgRGB(255,255,255),.40f);}
 NVGcolor muted() const {return nvgLerpRGBA(secondary(),nvgRGB(5,5,5),.25f);}
 NVGcolor dimAccent() const {auto c=accent();c.a=.18f;return c;}
 void text(NVGcontext* vg,float x,float y,float size,NVGcolor color,const std::string& t,int align=NVG_ALIGN_LEFT){
  nvgFontFaceId(vg,APP->window->uiFont->handle);nvgFontSize(vg,size*1.10f);nvgTextAlign(vg,align|NVG_ALIGN_MIDDLE);
  float width=nvgTextBounds(vg,0,0,t.c_str(),nullptr,nullptr);float available=box.size.x-12;
  if(width>available)nvgFontSize(vg,size*1.10f*available/width);
  nvgFillColor(vg,color);nvgText(vg,x,y,t.c_str(),nullptr);
 }
 void waveform(NVGcontext* vg,int osc,float top,float bottom){
  int bank=snapshot.set.bank[osc];
  float shape=clamp(module->params[osc?MetchaGemina::SHAPE2_PARAM:MetchaGemina::SHAPE1_PARAM].getValue(),0.f,1.f)*7;
  int i=int(shape),j=std::min(i+1,7);float frac=shape-i;
  float x[96]={}; const float* a=nullptr;const float* b=nullptr;
  auto interpolate = [&]() {
   for(int n=0;n<96;n++){int k=n*512/96;x[n]=clamp(a[k]+(b[k]-a[k])*frac,-1.25f,1.25f);}
  };
  if(bank==NB){
   MetchaGemina::MenuView::Read hold(module->menuView);
   if(!module->menuView.status.custom)return;
   a=module->menuView.wave.data()+512*i;b=module->menuView.wave.data()+512*j;interpolate();
  } else {
   a=tables().get(clamp(bank,0,NB-1),i,0);b=tables().get(clamp(bank,0,NB-1),j,0);interpolate();
  }
  nvgBeginPath(vg);nvgMoveTo(vg,6,(top+bottom)/2);nvgLineTo(vg,box.size.x-6,(top+bottom)/2);
  nvgStrokeColor(vg,dimAccent());nvgStrokeWidth(vg,.6f);nvgStroke(vg);
  nvgBeginPath(vg);
  for(int n=0;n<96;n++){float xx=6+(box.size.x-12)*n/95,yy=(top+bottom)/2-x[n]*(bottom-top)/2.5f;if(n)nvgLineTo(vg,xx,yy);else nvgMoveTo(vg,xx,yy);}
  nvgStrokeColor(vg,accent());nvgStrokeWidth(vg,1.2f);nvgStroke(vg);
 }
 void header(NVGcontext* vg,const std::string& label,const std::string& right="MENU"){
  text(vg,6,8,9,secondary(),label);
  text(vg,box.size.x-6,8,8,muted(),right,NVG_ALIGN_RIGHT);
 }
 bool drawContext(NVGcontext* vg){
  int id=module->contextParam.load();if(id<0||id>=16)return false;
  const char* names[]={"PITCH","FINE","FM 2 > 1","OSC 2 RATIO","OSC 1 SHAPE","OSC 2 SHAPE","FOLD","MACRO",
   "RATIO CV","FM 2 > 1 CV","FM 1 CV","FOLD CV","AUX CV","SHAPE 1 CV","SHAPE 2 CV","MACRO CV"};
  float v=module->params[id].getValue();char value[40];
  if(id==0)std::snprintf(value,sizeof(value),"%+.2f oct",v);
  else if(id==1)std::snprintf(value,sizeof(value),"%+.2f st",v);
  else if(id==3)std::snprintf(value,sizeof(value),"%.3g : 1",snapshot.set.quant?QRATIO[clamp(int(std::lround(v*15)),0,15)]:std::exp2((v-.5f)*6.f));
  else std::snprintf(value,sizeof(value),"%d%%",int(std::lround(v*100)));
  header(vg,names[id],value);
  if(id==4||id==5){waveform(vg,id==5,16,box.size.y-4);return true;}
  if(id==7){
   const auto& s=snapshot.set;std::string targets;const bool flags[]={s.comboB,s.tiltB,s.driveB,s.echoB,s.detuneB,s.decayB};
   const char* labels[]={"JOIN","TILT","DRIVE","ECHO","DETUNE","DECAY"};
   for(int i=0;i<6;i++)if(flags[i]){if(!targets.empty())targets+=" ";targets+=labels[i];}
   size_t split=targets.size()>26?targets.rfind(' ',26):std::string::npos;
   std::string line1=split==std::string::npos?targets:targets.substr(0,split);
   text(vg,6,box.size.y*.49f,11,accent(),snapshot.morph?"Preset morph":targets.empty()?"No routed targets":line1);
   if(!snapshot.morph&&split!=std::string::npos)text(vg,6,box.size.y*.77f,10,accent(),targets.substr(split+1));
   return true;
  }
  text(vg,box.size.x/2,box.size.y*.59f,21,accent(),value,NVG_ALIGN_CENTER);
  return true;
 }
 void drawEasy(NVGcontext* vg){
  if(snapshot.msgTime>0){header(vg,"GEMINA");text(vg,box.size.x/2,box.size.y*.58f,19,accent(),snapshot.msg,NVG_ALIGN_CENTER);return;}
  if(snapshot.presetMode){char a[24];std::snprintf(a,sizeof(a),"PRESET %03d",snapshot.slot+1);header(vg,a);
   char l1[9]={},l2[9]={};snapshot.lcd(l1,l2);text(vg,6,box.size.y*.45f,18,accent(),l1);text(vg,6,box.size.y*.80f,10,accent(),l2);return;}
  if(snapshot.focus==MetchaGemina::F_BANK1||snapshot.focus==MetchaGemina::F_BANK2){
   int o=snapshot.focus==MetchaGemina::F_BANK2;int b=snapshot.set.bank[o];header(vg,std::string(o?"OSC 2 / ":"OSC 1 / ")+(b==NB?"CUSTOM":tables().names[clamp(b,0,NB-1)]));waveform(vg,o,15,box.size.y-3);return;
  }
  if(snapshot.focus==MetchaGemina::F_COMBO){
   header(vg,std::string("JOIN")+(snapshot.set.comboB?" + MACRO":""));text(vg,6,box.size.y*.47f,19,accent(),JOIN_SHORT[clamp(snapshot.set.comboB?snapshot.comboNow:snapshot.set.combo,0,15)]);
   std::string banks=std::string("1: ")+(snapshot.set.bank[0]==NB?"Custom":tables().names[clamp(snapshot.set.bank[0],0,NB-1)])+"   2: "+(snapshot.set.bank[1]==NB?"Custom":tables().names[clamp(snapshot.set.bank[1],0,NB-1)]);
   text(vg,6,box.size.y*.82f,10,secondary(),banks);return;
  }
  if(snapshot.focus==MetchaGemina::F_CHORDTYPE){
   header(vg,"CHORD");text(vg,6,box.size.y*.54f,20,accent(),CHORD_BASE[snapshot.set.chordType].name);return;
  }
  char l1[9]={},l2[9]={};snapshot.lcd(l1,l2);header(vg,snapshot.lcdCursor()==0?"OSC / EDIT":"MOD / EDIT");
  text(vg,6,box.size.y*.48f,17,accent(),snapshot.lcdCursor()==0?l1:l2);
  text(vg,6,box.size.y*.82f,10,secondary(),snapshot.lcdCursor()==0?l2:l1);
 }
