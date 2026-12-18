 using M=MetchaGemina;
 using Lock=std::lock_guard<std::mutex>;
 int lastPanel=0;
 void step() override {
  M* m=dynamic_cast<M*>(module);
  if(m && m->panelTheme.load()!=lastPanel){
   lastPanel=clampTheme(m->panelTheme.load());
   auto panel=dynamic_cast<app::SvgPanel*>(getPanel());
   if(panel)panel->setBackground(Svg::load(asset::plugin(pluginInstance,THEME_FILES[lastPanel])));
  }
  ModuleWidget::step();
 }
 // Search stays inside Rack's own menu; pages are small enough to use at normal zoom.
 struct SearchBox:ui::TextField {
  std::vector<Preset> copy;int selected=0,category=-1,page=0,slotFilter=0;bool favorites=false;
  static const int PAGE=10;
  std::array<int,PAGE> indices{};
  std::array<ui::MenuItem*,PAGE> rows{};
  ui::MenuLabel* status=nullptr;
  ui::MenuItem* back=nullptr;ui::MenuItem* next=nullptr;
  std::string lastQuery;int lastPage=-99;
  void step() override {
   ui::TextField::step();
   auto q=getText();
   if(q!=lastQuery){page=0;lastQuery=q;lastPage=-99;}
   if(lastPage==page)return;
   std::vector<int> matches;
   for(int i=0;i<int(copy.size());i++){
    const auto& p=copy[i];auto value=string::f("%03d %d %s %s",i+1,i+1,p.name,CATEGORIES[p.category]);
    if((slotFilter==0||(slotFilter==1&&isFactorySlot(i))||(slotFilter==2&&!isFactorySlot(i)))&&(category<0||p.category==category)&&(!favorites||p.favorite)&&matchesSearch(value,q))matches.push_back(i);
   }
   int count=int(matches.size()),pages=std::max(1,(count+PAGE-1)/PAGE);page=math::clamp(page,0,pages-1);lastPage=page;
   status->text=std::to_string(count)+" results  |  Page "+std::to_string(page+1)+"/"+std::to_string(pages);
   back->disabled=page==0;next->disabled=page+1>=pages;
   for(int r=0;r<PAGE;r++){
    int k=page*PAGE+r;indices[r]=k<count?matches[k]:-1;auto* item=rows[r];
    item->disabled=indices[r]<0;
    if(item->disabled){item->text="-";item->rightText="";}
    else {int i=indices[r];item->text=string::f("%03d  %s%s",i+1,copy[i].name,copy[i].favorite?"  *":"");item->rightText=i==selected?"Selected":CATEGORIES[copy[i].category];}
   }
  }
 };
 struct PageItem:ui::MenuItem {
  SearchBox* field=nullptr;int delta=0;
  void onAction(const ActionEvent& e) override {if(!disabled)field->page+=delta;e.unconsume();}
 };
 static void presetBrowser(Menu* menu,M* m,int category=-1,bool favorites=false,int slotFilter=0){
  auto* field=new SearchBox;{Lock l(m->guard);field->copy=m->presets;field->selected=m->slot;}
  field->category=category;field->favorites=favorites;field->slotFilter=slotFilter;field->placeholder="Search name, number, category";field->box.size=Vec(238,22);field->indices.fill(-1);
  menu->addChild(field);field->status=createMenuLabel("Sounds");menu->addChild(field->status);
  for(int r=0;r<SearchBox::PAGE;r++){
   auto* row=createMenuItem("-", "",[=](){int i=field->indices[r];if(i>=0){Lock l(m->guard);m->loadPreset(i);}});
   row->disabled=true;field->rows[r]=row;menu->addChild(row);
  }
  for(int d:{-1,1}){auto* item=new PageItem;item->text=d<0?"Previous page":"Next page";item->field=field;item->delta=d;menu->addChild(item);if(d<0)field->back=item;else field->next=item;}
 }
 static void presetsMenu(Menu* sub,M* m){
  int counts[8]={};int fav=0;{Lock l(m->guard);for(const auto& p:m->presets){counts[clamp(p.category,0,7)]++;if(p.favorite)fav++;}}
  sub->addChild(createSubmenuItem("Factory slots","256",[=](Menu* menu){presetBrowser(menu,m,-1,false,1);}));
  sub->addChild(createSubmenuItem("All 384 slots","",[=](Menu* menu){presetBrowser(menu,m);}));
  sub->addChild(createSubmenuItem("User slots","128",[=](Menu* menu){presetBrowser(menu,m,-1,false,2);}));
  sub->addChild(createSubmenuItem("Favorites",std::to_string(fav),[=](Menu* menu){presetBrowser(menu,m,-1,true);}));
  sub->addChild(createMenuLabel("Sound categories"));
  for(int i=1;i<=7;i++)sub->addChild(createSubmenuItem(CATEGORIES[i],std::to_string(counts[i]),[=](Menu* menu){presetBrowser(menu,m,i);}));
  sub->addChild(createSubmenuItem(CATEGORIES[0],std::to_string(counts[0]),[=](Menu* menu){presetBrowser(menu,m,0);}));
 }
 struct WaveItem:ui::MenuItem {
  int bank=0;M* module=nullptr;bool selected=false;std::function<void()> action;
  void step() override {ui::MenuItem::step();box.size.x=std::max(box.size.x,145.f);}
  void draw(const DrawArgs& args) override {
   ui::MenuItem::draw(args);
   auto* a=tables().get(bank,0,0);float w=52,x=box.size.x-w-6,cy=box.size.y/2;
   nvgBeginPath(args.vg);
   for(int i=0;i<64;i++){float yy=cy-clamp(a[i*8],-1.f,1.f)*6.5f;if(i)nvgLineTo(args.vg,x+w*i/63,yy);else nvgMoveTo(args.vg,x,yy);}
   nvgStrokeWidth(args.vg,1.1f);nvgStrokeColor(args.vg,themeLcdColor(module?module->panelTheme.load():0));nvgStroke(args.vg);
  }
  void onAction(const ActionEvent& e) override {if(action)action();e.consume(this);}
 };
 static void chooseBank(M* m,int osc,int b){
  Lock l(m->guard);if(b==NB&&!m->wave)return;m->remember();m->set.bank[osc]=b;
  m->presetMode=false;m->morph=false;m->left=m->focus=m->normalFocus=osc?M::F_BANK2:M::F_BANK1;
 }
 static void banksMenu(Menu* sub,M* m,int osc){
  int current;bool custom;{Lock l(m->guard);current=m->set.bank[osc];custom=bool(m->wave);}
  const char* groups[]={"Basic / synthesis","Digital / acoustic","Strings / analog","Textures / hybrid"};
  for(int block=0;block<4;block++)sub->addChild(createSubmenuItem(groups[block],"",[=](Menu* group){
   for(int f=block*8;f<block*8+8;f++)group->addChild(createSubmenuItem(FAMILY[f],current/4==f?"Current":"",[=](Menu* child){
    for(int b=f*4;b<f*4+4;b++){auto* item=new WaveItem;item->bank=b;item->module=m;item->text=std::string(current==b?"* ":"")+tables().names[b];item->action=[=](){chooseBank(m,osc,b);};child->addChild(item);}
   }));
  }));
  if(custom)sub->addChild(createMenuItem("Custom WAV",current==NB?"Selected":"",[=](){chooseBank(m,osc,NB);}));
 }
 static void joinMenu(Menu* sub,M* m){
  int current;{Lock l(m->guard);current=m->set.combo;}
  for(int i=0;i<16;i++)sub->addChild(createMenuItem(JOIN_LABELS[i],current==i?"Selected":"",[=](){
   Lock l(m->guard);m->remember();m->set.combo=i;m->presetMode=false;m->morph=false;m->right=m->focus=m->normalFocus=M::F_COMBO;
  }));
 }
 static void chordsMenu(Menu* sub,M* m){
  struct Group{const char* name;int first,last;};
  static const Group groups[]={{"Intervals / octaves",0,15},{"Triads / inversions",15,25},{"Major / dominant 7",25,33},{"Minor / diminished 7",33,45},{"Suspended 7 / ninths",45,61},{"Elevenths / wide",61,64},{"Added tones / altered",64,72},{"Thirteenths / open",72,80},{"Sixths / altered / sus",80,89},{"Scales / wide",89,96}};
  int current;{Lock l(m->guard);current=m->set.chordType;}
  for(auto g:groups)sub->addChild(createSubmenuItem(g.name,current>=g.first&&current<g.last?"Current":"",[=](Menu* child){
   for(int i=g.first;i<g.last;i++){
    const auto& c=CHORD_BASE[i];std::string notes;for(int j=0;j<c.n;j++){if(j)notes+=" ";notes+=std::to_string(c.t[j]);}
    child->addChild(createMenuItem(std::string(current==i?"* ":"")+c.name,notes,[=](){Lock l(m->guard);m->remember();m->set.chordType=i;m->set.chord=true;m->presetMode=false;m->morph=false;m->left=m->focus=m->normalFocus=M::F_CHORDTYPE;}));
   }
  }));
 }
 static void macroMenu(Menu* sub,M* m){
  const char* labels[]={"JOIN","Tilt","Drive","Echo","Detune","Decay"};
  for(int i=0;i<6;i++)sub->addChild(createCheckMenuItem(labels[i],"",[=](){Lock l(m->guard);const auto& s=m->set;const bool flags[]={s.comboB,s.tiltB,s.driveB,s.echoB,s.detuneB,s.decayB};return flags[i];},[=](){m->menuCommands.fetch_xor(1u<<i);}));
 }
 static void randomMenu(Menu* sub,M* m){
  sub->addChild(createMenuItem("Generate new sound","",[=](){Lock l(m->guard);m->smart();}));
  sub->addChild(createMenuLabel("Keep these controls unchanged"));
  const char* labels[]={"Pitch / Fine","Wavetable banks","JOIN / routing","Shape 1 / 2","FM / Ratio / Quant","Fold / Macro / Tilt / Drive / Echo"};
  for(int i=0;i<6;i++)sub->addChild(createCheckMenuItem(labels[i],"",[=](){Lock l(m->guard);return bool(m->randomLocks&(1u<<i));},[=](){Lock l(m->guard);m->randomLocks^=1u<<i;}));
 }
 static void appearance(Menu* sub,M* m){
  for(int i=0;i<THEME_COUNT;i++)sub->addChild(createCheckMenuItem(THEME_NAMES[i],"",[=](){return m->panelTheme.load()==i;},[=](){m->panelTheme=i;}));
  sub->addChild(createMenuItem("Use this theme for new modules","",[=](){if(!saveGeminaPreferences(m->panelTheme.load()))osdialog_message(OSDIALOG_ERROR,OSDIALOG_OK,"Could not save global theme preference.");}));
 }
 static void interfaceMenu(Menu* sub,M* m){
  const char* labels[]={"Text","Oscilloscope","Spectrum"};
  for(int i=0;i<3;i++)sub->addChild(createCheckMenuItem(labels[i],"",[=](){return m->viewMode.load()==i;},[=](){m->viewMode=i;}));
  sub->addChild(createCheckMenuItem("Startup animation","",[=](){return m->intro.load()!=0;},[=](){m->intro=!m->intro.load();}));
  sub->addChild(createSubmenuItem("LCD brightness","",[=](Menu* child){for(int b:{25,50,75,100})child->addChild(createCheckMenuItem(std::to_string(b)+"%","",[=](){return m->brightness==b;},[=](){m->brightness=b;}));}));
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
    wave230::require(json_array_size(a)==PRESET_SLOTS||json_array_size(a)==LEGACY_PRESETS||json_array_size(a)==LEGACY_FACTORY);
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
 static void managePresets(Menu* sub,M* m){
   int id;std::string title;std::vector<Preset> copy;
   {Lock l(m->guard);id=m->slot;copy=m->presets;title=copy[id].name;}
   sub->addChild(createMenuLabel(std::to_string(id+1)+"  "+title));
   sub->addChild(createMenuItem("Save current sound to slot...","",[=](){
    char* value=osdialog_prompt(OSDIALOG_INFO,"Save sound to slot (1-384)",std::to_string(id+1).c_str());if(!value)return;
    std::string input(value);free(value);int chosen=0;
    try{size_t consumed=0;chosen=std::stoi(input,&consumed);if(consumed!=input.size())chosen=0;}catch(...){}
    if(chosen<1||chosen>PRESET_SLOTS){osdialog_message(OSDIALOG_WARNING,OSDIALOG_OK,"Enter a slot number from 1 to 384.");return;}
    std::string name;{Lock l(m->guard);name=m->presets[chosen-1].name;}
    std::string question="Overwrite slot "+std::to_string(chosen)+" ("+name+") with the current sound?";
    if(!osdialog_message(OSDIALOG_WARNING,OSDIALOG_YES_NO,question.c_str()))return;
    Lock l(m->guard);m->capture(m->presets[chosen-1]);m->slot=chosen-1;m->message("Saved!");
   }));
   sub->addChild(createMenuItem("Rename...","",[=](){
    char* text=osdialog_prompt(OSDIALOG_INFO,"Preset name (1-8 ASCII characters)",title.c_str());if(!text)return;
    std::string n(text);free(text);if(n.empty()||n.size()>8||n.find_first_not_of(" ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_+-./")!=std::string::npos){osdialog_message(OSDIALOG_WARNING,OSDIALOG_OK,"Use 1-8 letters, digits, spaces or _+-./");return;}
    Lock l(m->guard);std::snprintf(m->presets[id].name,9,"%s",n.c_str());
   }));
   sub->addChild(createSubmenuItem("Set category",CATEGORIES[copy[id].category],[=](Menu* child){for(int c=0;c<8;c++)child->addChild(createMenuItem(CATEGORIES[c],copy[id].category==c?"Selected":"",[=](){Lock l(m->guard);m->presets[id].category=c;}));}));
   sub->addChild(createMenuItem(copy[id].favorite?"Remove favorite":"Add favorite","",[=](){Lock l(m->guard);m->presets[id].favorite=!m->presets[id].favorite;}));
   sub->addChild(createMenuItem("Import bank...","",[=](){files(m,2);}));
   sub->addChild(createMenuItem("Export bank...","",[=](){files(m,3);}));
 }
 static void soundTools(Menu* menu,M* m){
  menu->addChild(createSubmenuItem("Smart randomize","",[=](Menu* sub){randomMenu(sub,m);}));
  bool canUndo,canRedo;int ab;{Lock l(m->guard);canUndo=m->undoValid;canRedo=m->redoValid;ab=m->abActive;}
  menu->addChild(createMenuItem("Undo last quick sound change","",[=](){Lock l(m->guard);m->undo();},!canUndo));
  menu->addChild(createMenuItem("Redo quick sound change","",[=](){Lock l(m->guard);m->redo();},!canRedo));
  menu->addChild(createMenuItem(std::string("Compare A/B - switch to ")+(ab?"A":"B"),"",[=](){Lock l(m->guard);m->switchAB();}));
 }
 static void wavMenu(Menu* sub,M* m){
  sub->addChild(createMenuLabel("Load into OSC 1 (shared custom slot)"));
  for(int n:{0,256,512,1024,2048,4096})sub->addChild(createMenuItem(n?std::to_string(n)+" samples per frame...":"Single cycle...","",[=](){files(m,0,n);}));
  sub->addChild(createMenuItem("Export OSC 1 as WAV...","",[=](){files(m,1);}));
 }
 static void qualityMenu(Menu* sub,M* m){
  const char* modes[]={"Eco (2x, linear)","Normal (4x, cubic)","Ultra (8x, cubic)"};
  for(int i=0;i<3;i++)sub->addChild(createCheckMenuItem(modes[i],"",[=](){return m->quality.load()==i;},[=](){m->quality=i;}));
 }
 static void allPresets(Menu* sub,M* m){
  sub->addChild(createSubmenuItem("Search all presets","384",[=](Menu* child){presetBrowser(child,m);}));
  sub->addChild(createSubmenuItem("Categories / favorites","",[=](Menu* child){presetsMenu(child,m);}));
  sub->addChild(createSubmenuItem("Manage presets","",[=](Menu* child){managePresets(child,m);}));
  sub->addChild(new MenuSeparator);
  sub->addChild(createMenuItem("Reset presets to factory...","",[=](){
   if(osdialog_message(OSDIALOG_WARNING,OSDIALOG_YES_NO,"Reset all 384 slots? Personal presets and edits will be lost."))m->menuCommands.fetch_or(64u);
  }));
 }
 // Both the LCD and the Rack context menu use this same compact hierarchy.
 static void quick(Menu* menu,M* m){
  menu->addChild(createMenuLabel("Gemina 2.0.0"));
  for(int o=0;o<2;o++)menu->addChild(createSubmenuItem(o?"2 - OSC 2 Wavetable":"1 - OSC 1 Wavetable","",[=](Menu* sub){banksMenu(sub,m,o);}));
  menu->addChild(createSubmenuItem("3 - JOIN mode","",[=](Menu* sub){joinMenu(sub,m);}));
  menu->addChild(createSubmenuItem("4 - Chord type","",[=](Menu* sub){chordsMenu(sub,m);}));
  menu->addChild(createSubmenuItem("5 - MACRO destinations","",[=](Menu* sub){macroMenu(sub,m);}));
  menu->addChild(new MenuSeparator);
  menu->addChild(createSubmenuItem("6 - Presets","",[=](Menu* sub){allPresets(sub,m);}));
  menu->addChild(createSubmenuItem("7 - Sound tools","",[=](Menu* sub){soundTools(sub,m);}));
  menu->addChild(new MenuSeparator);
  menu->addChild(createSubmenuItem("8 - Panel Theme",THEME_NAMES[clampTheme(m->panelTheme.load())],[=](Menu* sub){appearance(sub,m);}));
  menu->addChild(createSubmenuItem("9 - Display","",[=](Menu* sub){interfaceMenu(sub,m);}));
  const char* qualityNames[]={"Eco","Normal","Ultra"};
  menu->addChild(createSubmenuItem("10 - Audio quality",qualityNames[clamp(m->quality.load(),0,2)],[=](Menu* sub){qualityMenu(sub,m);}));
  menu->addChild(createSubmenuItem("11 - WAV import / export","",[=](Menu* sub){wavMenu(sub,m);}));
  menu->addChild(new MenuSeparator);
  menu->addChild(createMenuItem("12 - Quick guide...","",[](){osdialog_message(OSDIALOG_INFO,OSDIALOG_OK,"Click the LCD to open the numbered main menu. 1-5 select waveforms, JOIN, chords and MACRO routes. 6 browses and manages presets. 7 contains randomize, Undo/Redo and A/B. 8 changes the theme; 9 changes the display. Turn/drag the encoder to edit the selected setting. Press the encoder for preset Save, Step, Morph and Load. Set MACRO routes from menu 5. A/B compares sounds, not cables or stored preset banks.");}));
 }
