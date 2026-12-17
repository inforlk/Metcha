 using M=MetchaGemina;
 using Lock=std::lock_guard<std::mutex>;
 int lastPanel=0;
 void step() override {
  M* m=dynamic_cast<M*>(module);
  if(m && m->lightPanel.load()!=lastPanel){
   lastPanel=m->lightPanel.load();
   auto panel=dynamic_cast<app::SvgPanel*>(getPanel());
   if(panel)panel->setBackground(Svg::load(asset::plugin(pluginInstance,lastPanel?"res/Light.svg":"res/MetchaGemina.svg")));
  }
  ModuleWidget::step();
 }
 static void files(M* m,int op,int frame=512){
  bool save=op%2, wav=op<2;
  auto filters=osdialog_filters_parse(wav?"WAV:wav":"Gemina:json");
  char* path=osdialog_file(save?OSDIALOG_SAVE:OSDIALOG_OPEN,nullptr,save?(wav?"Gemina.wav":"Gemina.json"):nullptr,filters);
  osdialog_filters_free(filters);
  if(!path)return;
  std::string file(path);free(path);
  try{
   if(save&&system::getExtension(file).empty())file+=wav?".wav":".json";
   if(op==0){
    auto samples=wave230::decode(system::readFile(file),frame);
    m->installWave(std::move(samples));Lock l(m->guard);m->set.bank[0]=NB;m->left=M::F_BANK1;
   }else if(op==1){
    std::vector<float> x(4096);
    {Lock l(m->guard);int b=m->set.bank[0];auto& t=b==NB&&m->wave?*m->wave:tables();
     for(int i=0;i<8;i++)std::copy_n(t.get(b==NB?0:b,i,0),512,&x[i*512]);}
    system::writeFile(file,wave230::encode(x.data()));
   }else if(op==2){
    auto d=system::readFile(file);wave230::require(d.size()<4194304);
    std::unique_ptr<json_t,decltype(&json_decref)> root(json_loadb((char*)d.data(),d.size(),JSON_REJECT_DUPLICATES,nullptr),json_decref);
    wave230::require(bool(root));auto a=json_object_get(root.get(),"presets");
    wave230::require(json_array_size(a)==128||json_array_size(a)==64);
    for(size_t i=0;i<json_array_size(a);i++){
     auto p=json_array_get(a,i);auto k=json_object_get(p,"knobs");auto n=json_object_get(p,"name");
     wave230::require(json_is_string(n)&&json_string_length(n)<=8&&json_array_size(k)==8&&json_is_object(json_object_get(p,"settings")));
     for(int j=0;j<8;j++)wave230::require(json_is_number(json_array_get(k,j)));
    }
    if(osdialog_message(OSDIALOG_WARNING,OSDIALOG_YES_NO,"Replace the corresponding preset slots?")){Lock l(m->guard);m->loadBank(root.get());}
   }else{
    json_t* root;
    {Lock l(m->guard);root=m->dataToJson();}
    json_t* bank=json_object();json_object_set(bank,"presets",json_object_get(root,"presets"));json_decref(root);
    char* data=json_dumps(bank,JSON_COMPACT);json_decref(bank);wave230::require(data);
    wave230::Bytes bytes(data,data+strlen(data));free(data);system::writeFile(file,bytes);
   }
  }catch(...){osdialog_message(OSDIALOG_ERROR,OSDIALOG_OK,"Gemina: could not read or write this file. Check the format and frame size.");}
 }
 static void extras(Menu* menu,M* m){
  menu->addChild(createMenuLabel("Gemina 2.3.0"));
  menu->addChild(createSubmenuItem("Display","",[m](Menu* sub){
   const char* labels[]={"Text","Oscilloscope","Spectrum"};
   for(int i=0;i<3;i++)sub->addChild(createCheckMenuItem(labels[i],"",[=](){return m->viewMode==i;},[=](){m->viewMode=i;}));
   sub->addChild(createCheckMenuItem("Light panel","",[=](){return m->lightPanel!=0;},[=](){m->lightPanel=!m->lightPanel.load();}));
   sub->addChild(createCheckMenuItem("Startup animation","",[=](){return m->intro!=0;},[=](){m->intro=!m->intro.load();}));
   sub->addChild(createMenuLabel("LCD brightness"));
   for(int b:{25,50,75,100})sub->addChild(createCheckMenuItem(std::to_string(b)+"%","",[=](){return m->brightness==b;},[=](){m->brightness=b;}));
  }));
  for(int o=0;o<2;o++)menu->addChild(createSubmenuItem(o?"OSC 2 bank":"OSC 1 bank","",[=](Menu* sub){
   for(int f=0;f<32;f++)sub->addChild(createSubmenuItem(FAMILY[f],"",[=](Menu* child){
    for(int b=f*4;b<f*4+4;b++)child->addChild(createMenuItem(tables().names[b],"",[=](){Lock l(m->guard);m->set.bank[o]=b;m->left=m->focus=o?M::F_BANK2:M::F_BANK1;}));
   }));
   bool custom;{Lock l(m->guard);custom=bool(m->wave);}
   if(custom)sub->addChild(createMenuItem("Custom WAV","",[=](){Lock l(m->guard);m->set.bank[o]=NB;}));
  }));
  menu->addChild(createSubmenuItem("JOIN","",[=](Menu* sub){
   const char* names[]={"Solo","Ring","Min","Pong","Interleave","AND","XOR","Glitch","ADD","SUB","MAX","OR","NAND","MORPH (Macro)","FOLD","PHASE"};
   for(int i=0;i<16;i++)sub->addChild(createMenuItem(names[i],"",[=](){Lock l(m->guard);m->set.combo=i;m->right=M::F_COMBO;}));
  }));
  for(int group=0;group<2;group++)menu->addChild(createSubmenuItem(group?"Chords":"Presets","",[=](Menu* sub){
   for(int a=0;a<(group?96:128);a+=16)sub->addChild(createSubmenuItem(std::to_string(a+1)+" - "+std::to_string(a+16),"",[=](Menu* child){
    for(int i=a;i<a+16;i++){
     std::string title;{Lock l(m->guard);title=group?CHORD_BASE[i].name:m->presets[i].name;}
     child->addChild(createMenuItem(std::to_string(i+1)+"  "+title,"",[=](){Lock l(m->guard);
      if(group){m->set.chordType=i;m->set.chord=true;m->left=M::F_CHORDTYPE;}
      else{m->slot=i;m->apply(m->presets[i]);m->morph=false;m->message(m->presets[i].name);}
     }));
    }
   }));
  }));
  menu->addChild(createSubmenuItem("Manage presets","",[=](Menu* sub){
   int id;std::string title;std::vector<Preset> copy;
   {Lock l(m->guard);id=m->slot;copy=m->presets;title=copy[id].name;}
   sub->addChild(createMenuLabel(std::to_string(id+1)+"  "+title));
   sub->addChild(createMenuItem("Rename...","",[=](){
    char* text=osdialog_prompt(OSDIALOG_INFO,"Preset name (1-8 ASCII characters)",title.c_str());if(!text)return;
    std::string n(text);free(text);if(n.empty()||n.size()>8||n.find_first_not_of(" ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_+-./")!=std::string::npos){osdialog_message(OSDIALOG_WARNING,OSDIALOG_OK,"Use 1-8 letters, digits, spaces or _+-./");return;}
    Lock l(m->guard);std::snprintf(m->presets[id].name,9,"%s",n.c_str());
   }));
   sub->addChild(createMenuItem(copy[id].favorite?"Remove favorite":"Add favorite","",[=](){Lock l(m->guard);m->presets[id].favorite=!m->presets[id].favorite;}));
   sub->addChild(createMenuItem("Import bank...","",[=](){files(m,2);}));
   sub->addChild(createMenuItem("Export bank...","",[=](){files(m,3);}));
   sub->addChild(createMenuLabel("Favorites"));
   for(int i=0;i<128;i++)if(copy[i].favorite)sub->addChild(createMenuItem(std::to_string(i+1)+"  "+copy[i].name,"",[=](){Lock l(m->guard);m->slot=i;m->apply(m->presets[i]);m->morph=false;}));
  }));
  menu->addChild(createMenuItem("Smart randomize","",[=](){Lock l(m->guard);m->smart();}));
  menu->addChild(createSubmenuItem("Wavetables","",[=](Menu* sub){
   sub->addChild(createMenuLabel("Load into OSC 1 (shared custom slot)"));
   for(int n:{0,256,512,1024,2048,4096})sub->addChild(createMenuItem(n?std::to_string(n)+" samples per frame...":"Single cycle...","",[=](){files(m,0,n);}));
   sub->addChild(createMenuItem("Export OSC 1 as WAV...","",[=](){files(m,1);}));
  }));
 }
